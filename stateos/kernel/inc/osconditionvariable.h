/******************************************************************************

    @file    StateOS: osconditionvariable.h
    @author  Rajmund Szymanski
    @date    17.11.2025
    @brief   This file contains definitions for StateOS.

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

#ifndef __STATEOS_CND_H
#define __STATEOS_CND_H

#include "oskernel.h"
#include "osclock.h"
#include "osmutex.h"

/**
 * @defgroup conditionvariable Condition variable
 * @brief    condition variables
 * @{
 */

/* -------------------------------------------------------------------------- */

#define cndOne       ( false ) ///< notify one task
#define cndAll       ( true  ) ///< notify all tasks (broadcast)

/**
 * @brief   condition variable
 */

typedef struct __cnd cnd_t;

struct __cnd
{
	obj_t    obj;   ///< object header
};

typedef struct __cnd cnd_id [];

/******************************************************************************
 *
 * Name              : _CND_INIT
 *
 * Description       : create and initialize a condition variable object
 *
 * Parameters        : none
 *
 * Return            : condition variable object
 *
 * Note              : for internal use
 *
 ******************************************************************************/

#define               _CND_INIT() { _OBJ_INIT() }

/**
 * @brief   define and initialize a condition variable object
 *
 * @param   cnd        name of a pointer to condition variable object
 */

#define             OS_CND( cnd ) \
                       cnd_t cnd[] = { _CND_INIT() }

/** static alias of OS_CND() */
#define         static_CND( cnd ) \
                static cnd_t cnd[] = { _CND_INIT() }

/**
 * @brief   create and initialize a condition variable object
 *
 * @return  condition variable object
 *
 * @note    use only in 'C' code
 */

#ifndef __cplusplus
#define                CND_INIT() \
                      _CND_INIT()
#endif

/**
 * @brief   create and initialize a condition variable object
 *
 * @return  condition variable object as array (id)
 *
 * @note    use only in 'C' code
 */

#ifndef __cplusplus
#define                CND_CREATE() \
                     { CND_INIT  () }
/** alias of CND_CREATE() */
#define                CND_NEW \
                       CND_CREATE
#endif

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief   initialize a condition variable object
 *
 * @param   cnd        pointer to condition variable object
 *
 * @note    use only in thread mode
 */

void cnd_init( cnd_t *cnd );

/**
 * @brief   create and initialize a new condition variable object
 *
 * @return  pointer to condition variable object
 * @retval  NULL       object not created (not enough free memory)
 *
 * @note    use only in thread mode
 */

cnd_t *cnd_create( void );

/** alias of cnd_create() */
__STATIC_INLINE
cnd_t *cnd_new( void ) { return cnd_create(); }

/**
 * @brief   reset the condition variable object and wake up all waiting tasks with 'E_STOPPED' event value
 *
 * @param   cnd        pointer to condition variable object
 *
 * @note    use only in thread mode
 */

void cnd_reset( cnd_t *cnd );

/** alias of cnd_reset() */
__STATIC_INLINE
void cnd_kill( cnd_t *cnd ) { cnd_reset(cnd); }

/**
 * @brief   reset the condition variable object, wake up all waiting tasks with 'E_DELETED' event value and free allocated resource
 *
 * @param   cnd        pointer to condition variable object
 *
 * @note    use only in thread mode
 */

void cnd_destroy( cnd_t *cnd );

/** alias of cnd_destroy() */
__STATIC_INLINE
void cnd_delete( cnd_t *cnd ) { cnd_destroy(cnd); }

/**
 * @brief   wait for given duration of time on the condition variable releasing the currently owned mutex,
 *          and finally lock the mutex again
 *
 * @param   cnd        pointer to condition variable object
 * @param   mtx        currently owned mutex
 * @param   delay      duration of time (maximum number of ticks to wait on the condition variable object)
 *                     - IMMEDIATE: don't wait on the condition variable object
 *                     - INFINITE:  wait indefinitely on the condition variable object
 *
 * @retval  E_SUCCESS  condition variable object was successfully signalled; owned mutex was locked again
 * @retval  OWNERDEAD  owned mutex was locked again but previous owner of the mutex has stopped
 * @retval  E_FAILURE  mutex object can't be unlocked
 * @retval  E_STOPPED  condition variable or mutex object was reseted
 * @retval  E_DELETED  condition variable or mutex object was deleted
 * @retval  E_TIMEOUT  condition variable object was not signalled before the specified timeout expired; owned mutex was locked again
 *
 * @note    use only in thread mode
 */

int cnd_waitFor( cnd_t *cnd, mtx_t *mtx, cnt_t delay );

/**
 * @brief   wait until given timepoint on the condition variable releasing the currently owned mutex,
 *          and finally lock the mutex again
 *
 * @param   cnd        pointer to condition variable object
 * @param   mtx        currently owned mutex
 * @param   time       timepoint value
 *
 * @retval  E_SUCCESS  condition variable object was successfully signalled; owned mutex was locked again
 * @retval  OWNERDEAD  owned mutex was locked again but previous owner of the mutex has stopped
 * @retval  E_FAILURE  mutex object can't be unlocked
 * @retval  E_STOPPED  condition variable or mutex object was reseted
 * @retval  E_DELETED  condition variable or mutex object was deleted
 * @retval  E_TIMEOUT  condition variable object was not signalled before the specified timeout expired; owned mutex was locked again
 *
 * @note    use only in thread mode
 */

int cnd_waitUntil( cnd_t *cnd, mtx_t *mtx, cnt_t time );

/**
 * @brief   wait indefinitely on the condition variable releasing the currently owned mutex,
 *          and finally lock the mutex again
 *
 * @param   cnd        pointer to condition variable object
 * @param   mtx        currently owned mutex
 *
 * @retval  E_SUCCESS  condition variable object was successfully signalled; owned mutex was locked again
 * @retval  OWNERDEAD  owned mutex was locked again but previous owner of the mutex has stopped
 * @retval  E_FAILURE  mutex object can't be unlocked
 * @retval  E_STOPPED  condition variable or mutex object was reseted
 * @retval  E_DELETED  condition variable or mutex object was deleted
 *
 * @note    use only in thread mode
 */

__STATIC_INLINE
int cnd_wait( cnd_t *cnd, mtx_t *mtx ) { return cnd_waitFor(cnd, mtx, INFINITE); }

/**
 * @brief   signal one or all tasks that are waiting on the condition variable
 *
 * @param   cnd        pointer to condition variable object
 * @param   all        signal receiver
 *                     - cndOne: notify one task that is waiting on the condition variable
 *                     - cndAll: notify all tasks that are waiting on the condition variable
 *
 * @note    can be used in both thread and handler mode (for blockable interrupts)
 * @note    use ISR alias in blockable interrupt handlers
 */

void cnd_give( cnd_t *cnd, bool all );

/** ISR alias of cnd_give() */
__STATIC_INLINE
void cnd_giveISR( cnd_t *cnd, bool all ) { cnd_give(cnd, all); }

/**
 * @brief   signal one task waiting on the condition variable
 *
 * @param   cnd        pointer to condition variable object
 *
 * @note    can be used in both thread and handler mode (for blockable interrupts)
 */

__STATIC_INLINE
void cnd_notifyOne( cnd_t *cnd ) { cnd_give(cnd, cndOne); }

/**
 * @brief   signal all tasks waiting on the condition variable
 *
 * @param   cnd        pointer to condition variable object
 *
 * @note    can be used in both thread and handler mode (for blockable interrupts)
 */

__STATIC_INLINE
void cnd_notifyAll( cnd_t *cnd ) { cnd_give(cnd, cndAll); }

#ifdef __cplusplus
}
#endif

/* -------------------------------------------------------------------------- */

#if defined(__cplusplus) && (__cplusplus >= 201103L) && !defined(__STATEOS_STDCXX)
namespace stateos {

/**
 * @brief   create and initialize a condition variable object
 */

struct ConditionVariable : public __cnd
{
	/// constructor, see the constructor parameters of the class
	constexpr
	ConditionVariable(): __cnd _CND_INIT() {}

	~ConditionVariable() { assert(__cnd::obj.queue == nullptr); }

	/// move constructor
	ConditionVariable( ConditionVariable&& _src ): __cnd(_src)
	{
		assert(_src.obj.queue == nullptr);
	}

	ConditionVariable( const ConditionVariable& ) = delete;
	ConditionVariable& operator=( ConditionVariable&& ) = delete;
	ConditionVariable& operator=( const ConditionVariable& ) = delete;

	void reset    ()                               {        cnd_reset    (this); }                              ///< cnd_reset()
	void kill     ()                               {        cnd_kill     (this); }                              ///< cnd_kill()
	void destroy  ()                               {        cnd_destroy  (this); }                              ///< cnd_destroy()
	template<typename T>
	int  waitFor  ( mtx_t& _mtx, const T& _delay ) { return cnd_waitFor  (this, &_mtx, Clock::count(_delay)); } ///< cnd_waitFor()
	template<typename T>
	int  waitUntil( mtx_t& _mtx, const T& _time )  { return cnd_waitUntil(this, &_mtx, Clock::until(_time)); }  ///< cnd_waitUntil()
	int  wait     ( mtx_t& _mtx )                  { return cnd_wait     (this, &_mtx); }                       ///< cnd_wait()
	void give     ( bool   _all = cndAll )         {        cnd_give     (this,  _all); }                       ///< cnd_give()
	void giveISR  ( bool   _all = cndAll )         {        cnd_giveISR  (this,  _all); }                       ///< cnd_giveISR()
	void notifyOne()                               {        cnd_notifyOne(this); }                              ///< cnd_notifyOne()
	void notifyAll()                               {        cnd_notifyAll(this); }                              ///< cnd_notifyAll()
	/// wait for given duration of time until _stopWaiting() returns true (E_SUCCESS)
	template<typename T, typename F>
	int  waitFor  ( mtx_t& _mtx, const T& _delay, F _stopWaiting )
	{
		auto _time = Clock::count(_delay);
		return (_time == INFINITE) ? wait(_mtx, _stopWaiting)
		                           : waitUntil(_mtx, sys_time() + _time, _stopWaiting);
	}
	/// wait until given timepoint until _stopWaiting() returns true (E_SUCCESS)
	template<typename T, typename F>
	int  waitUntil( mtx_t& _mtx, const T& _time, F _stopWaiting )
	{
		int result = E_SUCCESS;
		while (!_stopWaiting() && (result = waitUntil(_mtx, _time)) == E_SUCCESS);
		if (result == E_TIMEOUT && _stopWaiting())  // the mutex is held again, the condition may have been satisfied during the timeout
			result = E_SUCCESS;
		return result;
	}
	/// wait indefinitely until _stopWaiting() returns true (E_SUCCESS)
	template<typename F>
	int  wait     ( mtx_t& _mtx, F _stopWaiting )
	{
		int result = E_SUCCESS;
		while (!_stopWaiting() && (result = wait(_mtx)) == E_SUCCESS);
		return result;
	}

#if __cplusplus >= 201402L
	using Ptr = std::unique_ptr<ConditionVariable>; ///< result type of Create()
#else
	using Ptr = ConditionVariable *; ///< result type of Create()
#endif

/**
 * @brief   create and initialize dynamic object with manageable resources
 *
 * @return  std::unique_ptr / pointer to ConditionVariable object
 *
 * @note    C++14+: the object is released by the returned std::unique_ptr (destroy() does not release it)
 * @note    use only in thread mode
 */

	static
	Ptr Create()
	{
		auto cnd = new (std::nothrow) ConditionVariable();
#if __cplusplus < 201402L // C++14+: the std::unique_ptr releases the object, not destroy()
		if (cnd != nullptr)
			cnd->__cnd::obj.res = cnd;
#endif
		return Ptr(cnd);
	}

};

}     //  namespace
#endif//__cplusplus

/* -------------------------------------------------------------------------- */

/** @} */

#endif//__STATEOS_CND_H
