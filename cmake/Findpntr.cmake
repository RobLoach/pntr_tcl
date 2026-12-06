# pntr, unless it's already there, like when pntr_tcl is part of another project.
if (NOT TARGET pntr)
    include(FetchContent)
    FetchContent_Declare(
        pntr
        GIT_REPOSITORY https://github.com/robloach/pntr.git
        GIT_TAG a1866d7cc86128814beeca86ef59872947c2cfb0
    )
    FetchContent_MakeAvailable(pntr)
endif()
