add_executable(loconet_virtual_bus virtual_bus/main.c virtual_bus/virtual_bus.c)
add_executable(loconet_decode decode/main.c)

foreach(example loconet_virtual_bus loconet_decode)
    target_link_libraries(${example} PRIVATE loconet)
    set_target_properties(${example} PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
    loconet_apply_build_flags(${example})
endforeach()

add_test(NAME virtual_bus COMMAND loconet_virtual_bus)
add_test(NAME decode COMMAND loconet_decode)
