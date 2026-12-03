/******************************************************************************

    @file    StateOS: osbarrier.h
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

#ifndef __STATEOS_BAR_H
#define __STATEOS_BAR_H

#include "oskernel.h"
#include "osclock.h"

/**
 * @defgroup barrier Barrier
 * @brief    barriers (synchronization of a group of tasks)
 * @{
 */

/**
 * @brief   barrier
 */

typedef struct __bar bar_t;

struct __bar
{
	obj_t    obj;   ///< object header

	unsigned limit; ///< limit of tasks blocked on the barrier object
};

typedef struct __bar bar_id [];

/******************************************************************************
 *
 * Name              : _BAR_INIT
 *
 * Description       : create and initialize a barrier object
 *
 * Parameters
 *   limit           : number of tasks that must call bar_wait[Until|For] function to release the barrier object
 *
 * Return            : barrier object
 *
 * Note              : for internal use
 *
 ******************************************************************************/

#define               _BAR_INIT( _limit ) { _OBJ_INIT(), _limit }

/**
 * @brief   define and initialize a barrier object
 *
 * @param   bar        name of a pointer to barrier object
 * @param   limit      number of tasks that must call bar_wait[Until|For] function to release the barrier object
 */

#define             OS_BAR( bar, limit ) \
                       bar_t bar[] = { _BAR_INIT( limit ) }

/** static alias of OS_BAR() */
#define         static_BAR( bar, limit ) \
                static bar_t bar[] = { _BAR_INIT( limit ) }

/**
 * @brief   create and initialize a barrier object
 *
 * @param   limit      number of tasks that must call bar_wait[Until|For] function to release the barrier object
 *
 * @return  barrier object
 *
 * @note    use only in 'C' code
 */

#ifndef __cplusplus
#define                BAR_INIT( limit ) \
                      _BAR_INIT( limit )
#endif

/**
 * @brief   create and initialize a barrier object
 *
 * @param   limit      number of tasks that must call bar_wait[Until|For] function to release the barrier object
 *
 * @return  barrier object as array (id)
 *
 * @note    use only in 'C' code
 */

#ifndef __cplusplus
#define                BAR_CREATE( limit ) \
                     { BAR_INIT  ( limit ) }
/** alias of BAR_CREATE() */
#define                BAR_NEW \
                       BAR_CREATE
#endif

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief   initialize a barrier object
 *
 * @param   bar        pointer to barrier object
 * @param   limit      number of tasks that must call bar_wait[Until|For] function to release the barrier object
 *
 * @note    use only in thread mode
 */

void bar_init( bar_t *bar, unsigned limit );

/**
 * @brief   create and initialize a new barrier object
 *
 * @param   limit      number of tasks that must call bar_wait[Until|For] function to release the barrier object
 *
 * @return  pointer to barrier object
 * @retval  NULL       object not created (not enough free memory)
 *
 * @note    use only in thread mode
 */

bar_t *bar_create( unsigned limit );

/** alias of bar_create() */
__STATIC_INLINE
bar_t *bar_new( unsigned limit ) { return bar_create(limit); }

/**
 * @brief   reset the barrier object and wake up all waiting tasks with 'E_STOPPED' event value
 *
 * @param   bar        pointer to barrier object
 *
 * @note    use only in thread mode
 */

void bar_reset( bar_t *bar );

/** alias of bar_reset() */
__STATIC_INLINE
void bar_kill( bar_t *bar ) { bar_reset(bar); }

/**
 * @brief   reset the barrier object, wake up all waiting tasks with 'E_DELETED' event value and free allocated resource
 *
 * @param   bar        pointer to barrier object
 *
 * @note    use only in thread mode
 */

void bar_destroy( bar_t *bar );

/** alias of bar_destroy() */
__STATIC_INLINE
void bar_delete( bar_t *bar ) { bar_destroy(bar); }

/**
 * @brief   wait for release the barrier object for given duration of time
 *
 * @param   bar        pointer to barrier object
 * @param   delay      duration of time (maximum number of ticks to wait for release the barrier object)
 *                     - IMMEDIATE: don't wait if the barrier object can't be released
 *                     - INFINITE:  wait indefinitely until the barrier object has been released
 *
 * @retval  E_SUCCESS  barrier object was successfully released
 * @retval  E_STOPPED  barrier object was reseted before the specified timeout expired
 * @retval  E_DELETED  barrier object was deleted before the specified timeout expired
 * @retval  E_TIMEOUT  barrier object was not released before the specified timeout expired
 *
 * @note    use only in thread mode
 */

int bar_waitFor( bar_t *bar, cnt_t delay );

/**
 * @brief   wait for release the barrier object until given timepoint
 *
 * @param   bar        pointer to barrier object
 * @param   time       timepoint value
 *
 * @retval  E_SUCCESS  barrier object was successfully released
 * @retval  E_STOPPED  barrier object was reseted before the specified timeout expired
 * @retval  E_DELETED  barrier object was deleted before the specified timeout expired
 * @retval  E_TIMEOUT  barrier object was not released before the specified timeout expired
 *
 * @note    use only in thread mode
 */

int bar_waitUntil( bar_t *bar, cnt_t time );

/**
 * @brief   wait indefinitely until the barrier object has been released
 *
 * @param   bar        pointer to barrier object
 *
 * @retval  E_SUCCESS  barrier object was successfully released
 * @retval  E_STOPPED  barrier object was reseted
 * @retval  E_DELETED  barrier object was deleted
 *
 * @note    use only in thread mode
 */

__STATIC_INLINE
int bar_wait( bar_t *bar ) { return bar_waitFor(bar, INFINITE); }

#ifdef __cplusplus
}
#endif

/* -------------------------------------------------------------------------- */

#if defined(__cplusplus) && (__cplusplus >= 201103L) && !defined(__STATEOS_STDCXX)
namespace stateos {

/**
 * @brief   create and initialize a barrier object
 *
 * @par     Constructor parameters
 *          - limit: number of tasks that must call wait[Until|For] function to release the barrier object
 */

struct Barrier : public __bar
{
	/// constructor, see the constructor parameters of the class
	constexpr
	Barrier( const unsigned _limit ): __bar _BAR_INIT(_limit) {}

	~Barrier() { assert(__bar::obj.queue == nullptr); }

	/// move constructor
	Barrier( Barrier&& _src ): __bar(_src)
	{
		assert(_src.obj.queue == nullptr);
	}

	Barrier( const Barrier& ) = delete;
	Barrier& operator=( Barrier&& ) = delete;
	Barrier& operator=( const Barrier& ) = delete;

	void reset    ()                  {        bar_reset    (this); }                       ///< bar_reset()
	void kill     ()                  {        bar_kill     (this); }                       ///< bar_kill()
	void destroy  ()                  {        bar_destroy  (this); }                       ///< bar_destroy()
	template<typename T>
	int  waitFor  ( const T& _delay ) { return bar_waitFor  (this, Clock::count(_delay)); } ///< bar_waitFor()
	template<typename T>
	int  waitUntil( const T& _time )  { return bar_waitUntil(this, Clock::until(_time)); }  ///< bar_waitUntil()
	int  wait     ()                  { return bar_wait     (this); }                       ///< bar_wait()

#if __cplusplus >= 201402L
	using Ptr = std::unique_ptr<Barrier>; ///< result type of Create()
#else
	using Ptr = Barrier *; ///< result type of Create()
#endif

/**
 * @brief   create and initialize dynamic object with manageable resources
 *
 * @param   _limit     number of tasks that must call bar_wait[Until|For] function to release the barrier object
 *
 * @return  std::unique_ptr / pointer to Barrier object
 *
 * @note    C++14+: the object is released by the returned std::unique_ptr (destroy() does not release it)
 * @note    use only in thread mode
 */

	static
	Ptr Create( const unsigned _limit )
	{
		auto bar = new (std::nothrow) Barrier(_limit);
#if __cplusplus < 201402L // C++14+: the std::unique_ptr releases the object, not destroy()
		if (bar != nullptr)
			bar->__bar::obj.res = bar;
#endif
		return Ptr(bar);
	}

};

}     //  namespace
#endif//__cplusplus

/* -------------------------------------------------------------------------- */

/** @} */

#endif//__STATEOS_BAR_H
