"""
Read and modify the .project and .cproject files of an STM32CubeIDE project.

    from cubeide import CubeIDEProject

    prj = CubeIDEProject("~/workspace/MyProject")
    prj.add_define("USE_HAL_DRIVER")                  # C and C++, Debug and Release
    prj.add_define("BAUD", 115200, config="Debug")
    prj.save()

    prj.add_link("ARTOS", "~/git/ARTOS/ARTOS")           # linked folder (.project)
    prj.add_source_folder("ARTOS")                       # source folder
    prj.add_include("ARTOS/kernel/inc")                  # include files for C and C++

    print(prj.linker_script)                          # STM32H723ZGTX_FLASH.ld
    prj.set_linker_script("STM32H723ZGTX_FLASH.ld")   # C e C++, Debug e Release

    prj.add_memory("RAM_D2", 0x30000000, "32K")
    prj.add_section(".eth_buffers",
                [".RxDecripSection", ".TxDecripSection",
                 ".RxArraySection", ".TxArraySection"],
                memory="RAM_D2")
    prj.save()

"""

import random
import re
import shutil
import xml.etree.ElementTree as ET
from pathlib import Path

TOOL = "com.st.stm32cube.ide.mcu.gnu.managedbuild.tool"
LANGS = ("c", "cpp")


class CubeIDEProject:

    def __init__(self, proj_name, cproj_name):
        self.project = ET.parse(proj_name).getroot()
        self.cproject = ET.parse(cproj_name).getroot()
        self._ld = {}       # linker scripts modified: file name -> text

    # ------------------------------------------------------------ information

    @property
    def name(self):
        return self.project.findtext("name")

    @property
    def configs(self):
        """Names of the configurations, usually Debug and Release"""
        return [c.get("name") for c in self._configurations()]

    def rename(self, new):
        """Change the name of the project. The folder on disk is not renamed"""
        if not new or new != new.strip() or re.search(r'[\\/:*?"<>|]', new):
            raise ValueError(f"invalid project name: {new!r}")
        old = self.name
        self.project.find("name").text = new

        # .cproject: the project element, and the paths that begin with /old
        for e in self.cproject.iter("project"):
            if e.get("name") == old:
                e.set("name", new)
            if e.get("id", "").startswith(old + "."):
                e.set("id", new + e.get("id")[len(old):])
        path = re.compile(r"(^|workspace_loc:)/" + re.escape(old) + r"(?=[/}]|$)")
        for e in self.cproject.iter():
            for key in ("value", "workspacePath", "buildPath"):
                if e.get(key):
                    e.set(key, path.sub(lambda m: f"{m.group(1)}/{new}", e.get(key)))

    # ---------------------------------------------------------------- defines
    # lang:   "c", "cpp" or None for both
    # config: "Debug", "Release" or None for all

    def defines(self, lang, config):
        """List of the defines of one compiler in one configuration"""
        return [v for o in self._options("definedsymbols", lang, config) for v in self._values(o)]

    def add_define(self, name, value=None, lang=None, config=None):
        """Add a define. If it already exists, its value is replaced"""
        text = name if value is None else f"{name}={value}"
        for opt in self._options("definedsymbols", lang, config, create="definedSymbols"):
            same = [e for e in opt if e.get("value").split("=")[0] == name]
            if same:
                same[0].set("value", text)
            else:
                self._append(opt, text)

    def add_defines(self, names, lang=None, config=None):
        for n in names:
            self.add_define(n, lang=lang, config=config)

    def remove_define(self, name, lang=None, config=None):
        for opt in self._options("definedsymbols", lang, config):
            for e in [e for e in opt if e.get("value").split("=")[0] == name]:
                opt.remove(e)

    # ---------------------------------------------------------- include paths

    def includes(self, lang, config):
        return [v for o in self._options("includepaths", lang, config) for v in self._values(o)]

    def add_include(self, path, lang=None, config=None):
        """path is relative to the project, for example "ARTOS/kernel/inc" """
        text = '"${workspace_loc:/${ProjName}/%s}"' % path
        for opt in self._options("includepaths", lang, config, create="includePath"):
            if text not in self._values(opt):
                self._append(opt, text)

    # -------------------------------------------------------- folders (.project)

    def add_link(self, name, target):
        """Show an external folder in the project, without copying it"""
        links = self.project.find("linkedResources")
        if links is None:
            links = ET.SubElement(self.project, "linkedResources")
        for old in [l for l in links if l.findtext("name") == name]:
            links.remove(old)
        uri = Path(target).expanduser().resolve().as_uri().replace("file:///", "file:/")
        link = ET.SubElement(links, "link")
        ET.SubElement(link, "name").text = name
        ET.SubElement(link, "type").text = "2"
        ET.SubElement(link, "locationURI").text = uri

    def add_source_folder(self, name, exclude=()):
        """Compile the files of a folder. exclude: paths relative to the folder"""
        for conf in self._configurations():
            entries = conf.find("sourceEntries")
            if entries is None:
                entries = ET.SubElement(conf, "sourceEntries")
            for old in entries.findall(f"entry[@name='{name}']"):
                entries.remove(old)
            attr = {"excluding": "|".join(exclude)} if exclude else {}
            attr.update(flags="VALUE_WORKSPACE_PATH|RESOLVED", kind="sourcePath", name=name)
            ET.SubElement(entries, "entry", attr)

    # ---------------------------------------------------------- linker script

    @property
    def linker_script(self):
        """Name of the linker script, relative to the project"""
        for opt in self.cproject.iter("option"):
            if opt.get("superClass", "").endswith(".linker.option.script") and opt.get("value"):
                m = re.fullmatch(r"\$\{workspace_loc:/\$\{ProjName\}/(.+)\}", opt.get("value"))
                return m.group(1) if m else opt.get("value")
        return None

    def set_mcu(self, mcu):
        """Change the MCU of the project, for example "STM32H753ZITx".
        The new MCU must have the same core and FPU"""
        old = None
        for opt in self.cproject.iter("option"):
            if opt.get("superClass", "").endswith(".option.target_mcu"):
                old = opt.get("value")
                break
        if old is None or old.lower() == mcu.lower():
            return
        for e in self.cproject.iter():
            if old.lower() in e.get("value", "").lower():
                value = e.get("value").replace(old, mcu)
                e.set("value", value.replace(old.upper(), mcu.upper()))

    def set_linker_script(self, filename, config=None):
        """Use another linker script, for example "STM32H723ZGTX_FLASH.ld" """
        if config is not None and config not in self.configs:
            raise ValueError(f"config must be one of {self.configs} or None, not {config!r}")
        for conf in self._configurations():
            if config not in (None, conf.get("name")):
                continue
            for l in LANGS:
                tool = conf.find(f".//tool[@superClass='{TOOL}.{l}.linker']")
                if tool is None:
                    continue
                cls = f"{TOOL}.{l}.linker.option.script"
                opt = tool.find(f"option[@superClass='{cls}']")
                if opt is None:
                    opt = ET.Element("option", {"id": f"{cls}.{random.randint(10**8, 2 * 10**9)}",
                                                "superClass": cls, "valueType": "string"})
                    tool.insert(0, opt)
                opt.set("value", "${workspace_loc:/${ProjName}/%s}" % filename)

    def memories(self):
        """Memory regions of the linker script: {name: (origin, length)}"""
        body = self._memory_block().group(2)
        found = re.findall(r"^\s*(\w+)\s*(?:\([^)]*\))?\s*:\s*ORIGIN\s*=\s*(\w+)\s*,\s*LENGTH\s*=\s*(\w+)",
                           body, flags=re.M)
        return {n: (int(o, 0), l) for n, o, l in found}

    def add_memory(self, name, origin, length):
        """Add a memory region, for example ("RAM_D2", 0x30000000, "32K")"""
        if name in self.memories():
            return
        m = self._memory_block()
        line = f"  {name} (xrw) : ORIGIN = 0x{origin:08x}, LENGTH = {length}\n"
        text = self._ld_text()
        self._ld[self.linker_script] = text[:m.end(2)] + line + text[m.end(2):]

    def add_section(self, name, inputs, memory, align=32):
        """Place some input sections in a memory region. They are not
        initialized at startup (NOLOAD). Those already placed are skipped"""
        if memory not in self.memories():
            raise ValueError(f"memory {memory} not in {self.linker_script}: {list(self.memories())}")
        text = self._ld_text()
        if re.search(r"^\s*" + re.escape(name) + r"\s*(\(NOLOAD\)\s*)?:", text, flags=re.M):
            return
        inputs = [i for i in inputs if not re.search(r"\(\s*" + re.escape(i) + r"\s*\)", text)]
        if not inputs:
            return
        body = "".join(f"    . = ALIGN({align});\n    *({i})\n" for i in inputs)
        block = f"  {name} (NOLOAD) :\n  {{\n{body}  }} >{memory}\n\n"
        # before the heap, or before the closing /DISCARD/
        m = (re.search(r"^[ \t]*(/\*[^\n]*\*/[ \t]*\n[ \t]*)?\._user_heap_stack", text, flags=re.M)
             or re.search(r"^[ \t]*/DISCARD/", text, flags=re.M))
        if m is None:
            raise ValueError(f"cannot find where to add {name} in {self.linker_script}")
        self._ld[self.linker_script] = text[:m.start()] + block + text[m.start():]

    def remove_section(self, name):
        """Remove an output section, for example ".lwip_sec" """
        text = self._ld_text()
        self._ld[self.linker_script] = re.sub(
            r"^[ \t]*" + re.escape(name) + r"\s*(\(NOLOAD\)\s*)?:\s*\{[^{}]*\}[^\n]*\n",
            "", text, flags=re.M)

    # ------------------------------------------------------------------- save

    def save(self, dest_path):
        """Write the modified files. The originals are kept once as .bak"""
        self._write(dest_path / ".project", self.project, '<?xml version="1.0" encoding="UTF-8"?>\n')
        self._write(dest_path / ".cproject", self.cproject,
                    '<?xml version="1.0" encoding="UTF-8" standalone="no"?>\n<?fileVersion 4.0.0?>')
        for filename, text in self._ld.items():
            self._backup(filename)
            (self.folder / filename).write_text(text, encoding="utf-8")

    # --------------------------------------------------------------- internals

    def _configurations(self):
        """The build configurations. CubeIDE also writes other <configuration>
        elements, without a name, in the refreshScope section"""
        return [c for c in self.cproject.iter("configuration") if c.get("name")]

    def _options(self, option, lang, config, create=None):
        """The <option> elements selected by lang and config"""
        if lang is not None and lang not in LANGS:
            raise ValueError(f"lang must be one of {LANGS} or None, not {lang!r}")
        if config is not None and config not in self.configs:
            raise ValueError(f"config must be one of {self.configs} or None, not {config!r}")
        found = []
        for conf in self._configurations():
            if config not in (None, conf.get("name")):
                continue
            for l in LANGS if lang is None else (lang,):
                tool = conf.find(f".//tool[@superClass='{TOOL}.{l}.compiler']")
                if tool is None:
                    raise ValueError(f"no {l} compiler in configuration {conf.get('name')}")
                cls = f"{TOOL}.{l}.compiler.option.{option}"
                opt = tool.find(f"option[@superClass='{cls}']")
                if opt is None and create:
                    opt = ET.Element("option", {
                        "IS_BUILTIN_EMPTY": "false", "IS_VALUE_EMPTY": "false",
                        "id": f"{cls}.{random.randint(10**8, 2 * 10**9)}",
                        "superClass": cls, "valueType": create})
                    tool.insert(len(tool.findall("option")), opt)
                if opt is not None:
                    found.append(opt)
        return found

    @staticmethod
    def _values(opt):
        return [e.get("value") for e in opt]

    @staticmethod
    def _append(opt, value):
        ET.SubElement(opt, "listOptionValue", {"builtIn": "false", "value": value})

    def _write(self, filename, root, header):
        #self._backup(filename)
        ET.indent(root, "\t")
        filename.write_text(header + ET.tostring(root, encoding="unicode") + "\n",
                                            encoding="utf-8")

    def _backup(self, filename):
        backup = self.folder / (filename + ".bak")
        if not backup.exists():
            shutil.copy(self.folder / filename, backup)

    def _ld_text(self):
        name = self.linker_script
        if name is None:
            raise ValueError("the project has no linker script")
        if name not in self._ld:
            return (self.folder / name).read_text(encoding="utf-8")
        return self._ld[name]

    def _memory_block(self):
        m = re.search(r"^(MEMORY\s*\{[^\n]*\n)(.*?)(^\s*\})", self._ld_text(), flags=re.M | re.S)
        if m is None:
            raise ValueError(f"no MEMORY block in {self.linker_script}")
        return m

