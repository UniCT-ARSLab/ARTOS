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

void ARTOS::MessageQueue::_put(void * msg)
{
	mut.acquire();

	t_queue_element * p = pool;
	if (p == NULL) {
		mut.release();
		return;	// no free space
	}

	memcpy(p->data, msg, element_size);
	pool = pool->next;

	p->next = NULL;

	if (head == NULL) {
		head = p;
		tail = p;
	}
	else {
		tail->next = p;
		tail = p;
	}

	mut.release();
}

bool ARTOS::MessageQueue::put(void * msg, bool blocking)
{
	if (!blocking) {
		if (!empty.down(false))
			return false;
	}
	else
		empty.down();

	_put(msg);

	full.up();

	return true;
}

bool ARTOS::MessageQueue::timed_put(void * msg, uint32_t timeout)
{
	if (!empty.timed_down(timeout))
		return false;

	_put(msg);

	full.up();

	return true;
}

void ARTOS::MessageQueue::_get(void * msg)
{
	mut.acquire();

	t_queue_element * p = head;
	assert (p != NULL);

	memcpy(msg, p->data, element_size);

	head = p->next;
	if (head == NULL)
		tail = NULL;

	p->next = pool;
	pool = p;

	mut.release();
}

bool ARTOS::MessageQueue::get(void * msg, bool blocking)
{
	if (!blocking) {
		if (!full.down(false))
			return false;
	}
	else
		full.down();

	_get(msg);

	empty.up();

	return true;
}

bool ARTOS::MessageQueue::timed_get(void * msg, uint32_t timeout)
{
	if (!full.timed_down(timeout))
		return false;

	_get(msg);

	empty.up();

	return true;
}
