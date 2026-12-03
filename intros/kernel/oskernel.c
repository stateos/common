/******************************************************************************

    @file    IntrOS: oskernel.c
    @author  Rajmund Szymanski
    @date    15.03.2023
    @brief   This file provides set of variables and functions for IntrOS.

 ******************************************************************************

   Copyright (c) 2018-2022 Rajmund Szymanski. All rights reserved.

   Permission is hereby granted, free of charge, to any person obtaining a copy
   of this software and associated documentation files (the "Software"), to
   deal in the Software without restriction, including without limitation the
   rights to use, copy, modify, merge, publish, distribute, sublicense, and/or
   sell copies of the Software, and to permit persons to whom the Software is
   furnished to do so, subject to the following conditions:

   The above copyright notice and this permission notice shall be included
   in all copies or substantial portions of the Software.

   THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS
   OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
   FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL
   THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
   LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
   FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
   IN THE SOFTWARE.

 ******************************************************************************/

#include "oskernel.h"
#include "inc/ostimer.h"
#include "inc/ostask.h"
#include "inc/osmutex.h"
#include "inc/oscriticalsection.h"

/* -------------------------------------------------------------------------- */
// SYSTEM TIMER SERVICES
/* -------------------------------------------------------------------------- */

void core_tmr_insert( tmr_t *tmr )
{
	tsk_t *nxt = System.cur;
	tsk_t *prv = nxt->hdr.prev;

	tmr->hdr.id = ID_TIMER;

	if (tmr != (tmr_t *)nxt) // the current object stays in the queue (see core_tsk_switch)
	{
		tmr->hdr.prev = prv;
		tmr->hdr.next = nxt;
		nxt->hdr.prev = tmr;
		prv->hdr.next = tmr;
	}
}

/* -------------------------------------------------------------------------- */

void core_tmr_remove( tmr_t *tmr )
{
	tsk_t *prv = tmr->hdr.prev;
	tsk_t *nxt = tmr->hdr.next;

	tmr->hdr.id = ID_STOPPED;

	if (tmr != (tmr_t *)System.cur) // the current object is removed from the queue by core_tsk_switch
	{
		nxt->hdr.prev = prv;
		prv->hdr.next = nxt;
	}
}

/* -------------------------------------------------------------------------- */
// SYSTEM MUTEX SERVICES
/* -------------------------------------------------------------------------- */

void core_mtx_link( mtx_t *mtx, tsk_t *tsk )
{
	mtx->owner = tsk;

	if (tsk)
	{
		mtx->list = tsk->mtx.list;
		tsk->mtx.list = mtx;
	}
}

/* -------------------------------------------------------------------------- */

void core_mtx_unlink( mtx_t *mtx )
{
	tsk_t *tsk = mtx->owner;
	mtx_t **lst;

	if (tsk)
	{
		for (lst = &tsk->mtx.list; *lst != NULL; lst = &(*lst)->list)
		{
			if (*lst == mtx)
			{
				*lst = mtx->list;
				break;
			}
		}

		mtx->list  = NULL;
		mtx->owner = NULL;
	}
}

/* -------------------------------------------------------------------------- */

tsk_t *core_mtx_transfer( mtx_t *mtx, int event )
{
	tsk_t *tsk;

	core_mtx_unlink(mtx);
	tsk = core_one_wakeup(&mtx->obj.queue, event);
	core_mtx_link(mtx, tsk);

	return tsk;
}

/* -------------------------------------------------------------------------- */

void core_mtx_reset( mtx_t *mtx, int event )
{
	core_mtx_unlink(mtx);
	core_all_wakeup(&mtx->obj.queue, event);
}

/* -------------------------------------------------------------------------- */
// SYSTEM TASK SERVICES
/* -------------------------------------------------------------------------- */

void core_tsk_insert( tsk_t *tsk )
{
	tsk_t *nxt = System.cur;
	tsk_t *prv = nxt->hdr.prev;

	tsk->hdr.id = ID_READY;

	if (tsk != nxt) // the current object stays in the queue (see core_tsk_switch)
	{
		tsk->hdr.prev = prv;
		tsk->hdr.next = nxt;
		nxt->hdr.prev = tsk;
		prv->hdr.next = tsk;
	}
}

/* -------------------------------------------------------------------------- */

void core_tsk_remove( tsk_t *tsk )
{
	tsk_t *prv = tsk->hdr.prev;
	tsk_t *nxt = tsk->hdr.next;

	tsk->hdr.id = ID_STOPPED;

	if (tsk != System.cur) // the current object is removed from the queue by core_tsk_switch
	{
		nxt->hdr.prev = prv;
		prv->hdr.next = nxt;
	}

	if (tsk == System.tsk)
		System.tsk = NULL;

	if (tsk == System.cur)
		core_ctx_switch();
}

/* -------------------------------------------------------------------------- */

void core_tsk_append( tsk_t **que, tsk_t *tsk )
{
	tsk->guard = que;
	tsk->obj.queue = NULL; // must be before while loop

	while (*que)
		que = &(*que)->obj.queue;

	*que = tsk;
}

/* -------------------------------------------------------------------------- */

void core_tsk_wakeup( tsk_t *tsk, int event )
{
	tsk_t **que = tsk->guard;

	if (que)
	{
		tsk->delay = 0;
		tsk->guard = 0;
		tsk->event = event;
		while (*que != tsk)
			que = &(*que)->obj.queue;
		*que = tsk->obj.queue;
	}
}

/* -------------------------------------------------------------------------- */

int core_tsk_wait( tsk_t **que, tsk_t *tsk )
{
	if (que)
		core_tsk_append(que, tsk);

	if (tsk == System.cur)
		core_ctx_switch();

	return tsk->event;
}

/* -------------------------------------------------------------------------- */

int core_tsk_waitFor( tsk_t **que, cnt_t delay )
{
	tsk_t *cur = System.cur;

	assert_tsk_context();

	cur->start = core_sys_time();
	cur->delay = delay;

	if (cur->delay == IMMEDIATE && que != &cur->obj.queue) // tsk_sleep* gives up the processor anyway
		return E_TIMEOUT;

	return core_tsk_wait(que, cur);
}

/* -------------------------------------------------------------------------- */

int core_tsk_waitNext( tsk_t **que, cnt_t delay )
{
	tsk_t *cur = System.cur;

	assert_tsk_context();

	cur->delay = delay;

	return core_tsk_wait(que, cur);
}

/* -------------------------------------------------------------------------- */

int core_tsk_waitUntil( tsk_t **que, cnt_t time )
{
	tsk_t *cur = System.cur;

	assert_tsk_context();

	cur->start = core_sys_time();
	cur->delay = time - cur->start;
	if (cur->delay > CNT_LIMIT)
		cur->delay = 0;

	if (cur->delay == IMMEDIATE && que != &cur->obj.queue) // tsk_sleep* gives up the processor anyway
		return E_TIMEOUT;

	return core_tsk_wait(que, cur);
}

/* -------------------------------------------------------------------------- */

tsk_t *core_one_wakeup( tsk_t **que, int event )
{
	tsk_t *tsk = *que;

	if (tsk)
	{
		tsk->guard = 0;
		tsk->delay = 0;
		tsk->event = event;
		*que = tsk->obj.queue;
	}

	return tsk;
}

/* -------------------------------------------------------------------------- */

unsigned core_num_wakeup( tsk_t **que, int event, unsigned num )
{
	unsigned cnt = 0;

	while (num > 0 && core_one_wakeup(que, event)) { cnt++; num--; }

	return cnt;
}

/* -------------------------------------------------------------------------- */

void core_all_wakeup( tsk_t **que, int event )
{
	while (core_one_wakeup(que, event));
}

/* -------------------------------------------------------------------------- */

unsigned core_tsk_count( tsk_t **que )
{
	unsigned cnt = 0;

	while (*que) { que = &(*que)->obj.queue; cnt++; }

	return cnt;
}

/* -------------------------------------------------------------------------- */

void core_ctx_init( tsk_t *tsk )
{
	assert(tsk == &MAIN || tsk->size>STK_OVER(0)); // the stack of the main task grows down from stack, its size is unknown
	assert(tsk->stack); // the main task of a port without MAIN_TOP: port_sys_init sets its stack
#ifdef DEBUG
	// do not fill the stack in use: by the task itself or by a timer callback (it runs on the stack of the last task)
	uintptr_t sp = (uintptr_t)port_get_sp();
	if (sp < (uintptr_t)tsk->stack || sp >= (uintptr_t)tsk->stack + tsk->size)
		memset(tsk->stack, 0xFF, tsk->size);
#endif
#if OS_TASK_EXIT == 0
	port_ctx_init(&tsk->ctx.reg, (stk_t *)STK_CROP(tsk->stack, tsk->size), core_tsk_loop);
#else
	port_ctx_init(&tsk->ctx.reg, (stk_t *)STK_CROP(tsk->stack, tsk->size), core_tsk_exec);
#endif
}

/* -------------------------------------------------------------------------- */
#ifdef DEBUG

size_t core_stk_space( tsk_t *tsk )
{
	void *stk = tsk->stack;
	uint8_t *ptr = stk;
	if (tsk == &MAIN) return 0; // the stack of the main task grows down from stack, its size is unknown
	while (*ptr == 0xFF) ptr++;
	return (uintptr_t)ptr - (uintptr_t)stk;
}

static
bool priv_stk_integrity( tsk_t *tsk, void *sp )
{
	void *tp;
	if (tsk == &MAIN) return true;
	tp = tsk->stack + STK_SIZE(0);
	if (sp < tp) return false;
#if (__MPU_USED == 0) && ((OS_GUARD_SIZE) > 0)
	if (core_stk_space(tsk) < STK_OVER(0)) return false;
#endif
	return true;
}

bool core_ctx_integrity( tsk_t *tsk )
{
	void *sp = tsk->ctx.reg.sp;
	return priv_stk_integrity(tsk, sp);
}

bool core_stk_integrity( void )
{
	tsk_t *tsk = System.cur;
	void *sp = port_get_sp();
	return priv_stk_integrity(tsk, sp);
}

#endif
/* -------------------------------------------------------------------------- */

void core_ctx_switch( void )
{
	assert_tsk_context();

	sys_lock();
	{
#if __FPU_USED == 1
		port_fpu_save(&System.cur->ctx.reg); // setjmp / longjmp do not keep the whole state of the fpu (FPSCR)
#endif
		if (setjmp(System.cur->ctx.buf) == 0)
			core_tsk_switch();
	}
	sys_unlock();
}

/* -------------------------------------------------------------------------- */

void core_tsk_loop( void )
{
	for (;;)
	{
		port_clr_lock();
		((fun_a *)System.cur->proc)(System.cur->arg);
		core_ctx_switch();
	}
}

/* -------------------------------------------------------------------------- */
#if OS_TASK_EXIT

void core_tsk_exec( void )
{
	port_clr_lock();
	((fun_a *)System.cur->proc)(System.cur->arg);
	tsk_stop();
}

#endif
/* -------------------------------------------------------------------------- */

static
bool priv_tmr_expired( tmr_t *tmr )
{
	if ((cnt_t)(core_sys_time() - tmr->start + 1) > tmr->delay) // cnt_t may be promoted to int
	{
		tmr->start += tmr->delay;
		tmr->delay = tmr->period;
		return true;
	}

	return false;
}

static
bool priv_tmr_countdown( tmr_t *tmr )
{
	bool countdown;

	port_set_lock();
	{
		countdown = !priv_tmr_expired(tmr);
	}
	port_clr_lock();

	return countdown;
}

/* -------------------------------------------------------------------------- */

void core_tsk_switch( void )
{
	tsk_t *cur;
	tmr_t *tmr;

	assert_ctx_integrity(System.cur);

	for (;;)
	{
		port_set_lock();
		{
			tsk_t *old = System.cur;
			cur = System.cur = old->hdr.next;
			if (old->hdr.id == ID_STOPPED) // stopped while it was the current object: remove it from the queue now
			{
				tsk_t *prv = old->hdr.prev;
				cur->hdr.prev = prv;
				prv->hdr.next = cur;
			}
		}
		port_clr_lock();

		if (cur->hdr.id == ID_STOPPED)
			continue;
		else
		if (cur->hdr.id == ID_TIMER)
		{
			port_set_lock();
			{
				tmr = (tmr_t *)cur;

				// expiry and callback in one critical section: an interrupt may stop or restart the timer
				if (tmr->hdr.id == ID_TIMER && (tmr->delay == 0 || priv_tmr_expired(tmr)))
				{
					if (tmr->delay == 0)          // timer started with IMMEDIATE delay
						tmr->delay = tmr->period; // has not been counted down

					if (tmr->proc)
						((fun_a *)tmr->proc)(tmr->arg);

					if (tmr->delay == 0)
						core_tmr_remove(tmr);

					core_all_wakeup(&tmr->obj.queue, E_SUCCESS);
				}
			}
			port_clr_lock();

			continue;
		}
		else
		if (cur->delay && priv_tmr_countdown((tmr_t *)cur))
			continue;
		else
		if (cur->hdr.id == ID_READY)
		{
			port_set_lock();
			{
				core_tsk_wakeup(cur, E_TIMEOUT);
			}
			port_clr_lock();

			if (System.tsk != NULL && System.tsk != cur)
				continue;

			break;
		}
	}

#if __MPU_USED == 1
//	port_mpu_disable();
	port_mpu_stackUpdate(cur == &MAIN ? NULL : cur->stack);
//	port_mpu_enable();
#endif

	assert_ctx_integrity(System.cur);

#if __FPU_USED == 1
	port_fpu_load(&cur->ctx.reg);
#endif

	longjmp(cur->ctx.buf, 1);
}

/* -------------------------------------------------------------------------- */
