# pntr, unless it's already there, like when pntr_tcl is part of another project.
if (NOT TARGET pntr)
    include(FetchContent)
    FetchContent_Declare(
        pntr
        GIT_REPOSITORY https://github.com/robloach/pntr.git
        GIT_TAG de5863f445ca4bcd186a9824af7ef672a83d950e
    )
    FetchContent_MakeAvailable(pntr)
endif()
