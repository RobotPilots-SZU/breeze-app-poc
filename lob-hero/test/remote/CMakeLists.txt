cmake_minimum_required(VERSION 3.20)

if(NOT BOARD)
	set(BOARD rm_typec)
endif()

list(APPEND ZEPHYR_EXTRA_MODULES
	"${WEST_TOPDIR}/breeze-modules"
	"${WEST_TOPDIR}/lob-hero/common"
)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(lob_hero_remote_test)

target_link_libraries(app PRIVATE
	lob_hero::interface
	lob_hero::sensors
	breeze::module::models
)
target_sources(app
	PRIVATE
		./main.cpp
)
