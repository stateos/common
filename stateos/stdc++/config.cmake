include_guard(GLOBAL)

project(stateos-stdc++)

add_library(stateos-stdc++ INTERFACE)
add_library(stateos::stdc++ ALIAS stateos-stdc++)
target_link_libraries(stateos-stdc++ INTERFACE stateos::kernel)

target_compile_definitions(stateos-stdc++
	INTERFACE
	_GLIBCXX_HAS_GTHREADS
	__STATEOS_STDCXX
)

target_sources(stateos-stdc++
	INTERFACE
	${CMAKE_CURRENT_LIST_DIR}/src/emutls.cc
	${CMAKE_CURRENT_LIST_DIR}/src/chrono.cc
	${CMAKE_CURRENT_LIST_DIR}/src/future.cc
	${CMAKE_CURRENT_LIST_DIR}/src/mutex.cc
	${CMAKE_CURRENT_LIST_DIR}/src/condition_variable.cc
	${CMAKE_CURRENT_LIST_DIR}/src/thread.cc
)

# destructors of the thread_local objects (__cxa_thread_atexit), the toolchain sets -fno-use-cxa-atexit
target_compile_options(stateos-stdc++
	INTERFACE
	$<$<COMPILE_LANGUAGE:CXX>:-fuse-cxa-atexit>
)

target_include_directories(stateos-stdc++
	INTERFACE
	${CMAKE_CURRENT_LIST_DIR}
)
