# pntr, unless it's already there, like when pntr_tcl is part of another project.
if (NOT TARGET pntr)
    include(FetchContent)
    FetchContent_Declare(
        pntr
        GIT_REPOSITORY https://github.com/robloach/pntr.git
        GIT_TAG cf9691e5634c6ca0e3d7d7354ce6a9831d83bfab
    )
    FetchContent_MakeAvailable(pntr)
endif()
