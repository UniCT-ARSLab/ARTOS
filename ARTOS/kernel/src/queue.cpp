/*
 * queue.cpp
 *
 *  Created on: Dec 9, 2026
 *      Author: corrado
 */


#include <stdio.h>
#include <string.h>
#include <assert.h>
#include "queue.h"
#include "stm32hal.h"

ARTOS::MessageQueue::MessageQueue(int sz, int _el_size)
	: size(sz), element_size(_el_size), pool(NULL), head(NULL), tail(NULL)
{
	// allocate queue elements
	for (int i = 0; i < size;i++) {
		t_queue_element * p = (t_queue_element *)artos_allocate(sizeof(t_queue_element));
		p->data = artos_allocate(element_size);
		p->next = pool;
		pool = p;
	}
	empty.set_value(size);
}

ARTOS::MessageQueue::~MessageQueue()
{
	// allocate queue elements
	t_queue_element * p = pool;
	while (p != NULL) {
		t_queue_element * next = p->next;
		artos_free(p->data);
		artos_free(p);
		p = next;
	}
	p = head;
	while (p != NULL) {
		t_queue_element * next = p->next;
		artos_free(p->data);
		artos_free(p);
		p = next;
	}
}

// The lists are protected by disabling the interrupts and not by a mutex,
// because they are also used by the ISRs. The message is copied outside the
// critical sections: in that moment the element does not belong to any list
bool ARTOS::MessageQueue::_put(void * msg)
{
	uint32_t primask = __get_PRIMASK();
	__disable_irq();
	t_queue_element * p = pool;
	if (p != NULL)
		pool = p->next;
	__set_PRIMASK(primask);

	if (p == NULL)
		return false;	// no free space, only possible before ARTOS::Run()

	memcpy(p->data, msg, element_size);
	p->next = NULL;

	__disable_irq();
	if (head == NULL)
		head = p;
	else
		tail->next = p;
	tail = p;
	__set_PRIMASK(primask);

	full.up();
	return true;
}

bool ARTOS::MessageQueue::put(void * msg, bool blocking)
{
	// an ISR cannot wait: if the queue is full, the message is lost
	if (__get_IPSR() != 0)
		blocking = false;

	if (!blocking) {
		if (!empty.down(false))
			return false;
	}
	else
		empty.down();

	return _put(msg);
}

bool ARTOS::MessageQueue::timed_put(void * msg, uint32_t timeout)
{
	if (!empty.timed_down(timeout))
		return false;

	return _put(msg);
}

bool ARTOS::MessageQueue::_get(void * msg)
{
	uint32_t primask = __get_PRIMASK();
	__disable_irq();
	t_queue_element * p = head;
	if (p != NULL) {
		head = p->next;
		if (head == NULL)
			tail = NULL;
	}
	__set_PRIMASK(primask);

	if (p == NULL)
		return false;

	memcpy(msg, p->data, element_size);

	__disable_irq();
	p->next = pool;
	pool = p;
	__set_PRIMASK(primask);

	empty.up();
	return true;
}

bool ARTOS::MessageQueue::get(void * msg, bool blocking)
{
	if (!blocking) {
		if (!full.down(false))
			return false;
	}
	else
		full.down();

	return _get(msg);
}

bool ARTOS::MessageQueue::timed_get(void * msg, uint32_t timeout)
{
	if (!full.timed_down(timeout))
		return false;

	return _get(msg);
}
