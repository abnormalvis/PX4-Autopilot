############################################################################
#
#   Minimal NMPC demo module
#
############################################################################

px4_add_module(
    MODULE examples__nmpc_demo
    MAIN nmpc_demo
    COMPILE_FLAGS
    SRCS
        nmpc_demo.cpp
    DEPENDS
        px4_work_queue
)
