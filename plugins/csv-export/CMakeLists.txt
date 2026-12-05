add_library(csv-export MODULE csv_export.cpp)
target_link_libraries(csv-export PRIVATE pspstudio::capi)
target_include_directories(csv-export PRIVATE ${PROJECT_SOURCE_DIR}/core/include)
target_compile_definitions(csv-export PRIVATE PSP_PLUGIN_BUILD)
