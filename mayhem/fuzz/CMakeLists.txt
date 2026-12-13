# Fuzz harnesses for openFrameworks, built as headless OF "apps" with upstream's
# own CMake (libs/openFrameworksCompiled/project/CMake). The core and the addon
# sources are compiled in THIS build tree with the sanitizer flags from
# CMAKE_C(XX)_FLAGS, so the fuzzed code is instrumented; nothing is written to
# libs/openFrameworksCompiled.
cmake_minimum_required(VERSION 3.22)
get_filename_component(OF_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../.." ABSOLUTE)
project(of_fuzz LANGUAGES C CXX)
include("${OF_ROOT}/libs/openFrameworksCompiled/project/CMake/openFrameworks.cmake")

set(FUZZ_OUT "${OF_ROOT}/mayhem/out" CACHE PATH "where the fuzzer binaries go")
set(LIB_FUZZING_ENGINE "-fsanitize=fuzzer" CACHE STRING "libFuzzer link flag")
set(STANDALONE_MAIN_OBJ "" CACHE FILEPATH "standalone driver object")
set(LSAN_OFF_OBJ "" CACHE FILEPATH "lsan_off object")

set(FUZZERS
	fuzz_osc:ofxOsc
	fuzz_xmlsettings:ofxXmlSettings
	fuzz_svg:ofxSvg
	fuzz_ply:
	fuzz_xml_params:
	fuzz_json_params:
	fuzz_utils:
	fuzz_image:)

foreach(entry IN LISTS FUZZERS)
	string(REPLACE ":" ";" parts "${entry}")
	list(GET parts 0 name)
	list(LENGTH parts n)
	set(addons "")
	if(n GREATER 1)
		list(GET parts 1 addons)
	endif()
	foreach(variant fuzz standalone)
		if(variant STREQUAL "fuzz")
			set(tgt ${name})
		else()
			set(tgt ${name}-standalone)
		endif()
		of_add_app(${tgt} SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/${name}.cpp" ADDONS ${addons} NO_ADDONS_MAKE)
		target_include_directories(${tgt} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
		target_link_libraries(${tgt} PRIVATE "${LSAN_OFF_OBJ}")
		if(variant STREQUAL "fuzz")
			separate_arguments(lfe UNIX_COMMAND "${LIB_FUZZING_ENGINE}")
			target_link_options(${tgt} PRIVATE ${lfe})
		else()
			target_link_libraries(${tgt} PRIVATE "${STANDALONE_MAIN_OBJ}")
		endif()
		# OFApp.cmake names Debug binaries <app>_debug; keep the Mayhemfile names
		set_target_properties(${tgt} PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${FUZZ_OUT}" OUTPUT_NAME_DEBUG ${tgt})
		foreach(config Debug Release RelWithDebInfo MinSizeRel)
			string(TOUPPER ${config} upper)
			set_target_properties(${tgt} PROPERTIES RUNTIME_OUTPUT_DIRECTORY_${upper} "${FUZZ_OUT}")
		endforeach()
	endforeach()
endforeach()
