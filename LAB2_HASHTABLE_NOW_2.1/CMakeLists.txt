# CMakeList.txt: проект CMake для LAB2_HASHTABLE_NOW_2.1; включите исходный код и определения,
# укажите здесь логику для конкретного проекта.
#

# Добавьте источник в исполняемый файл этого проекта.
add_executable (LAB2_HASHTABLE_NOW_2.1 "LAB2_HASHTABLE_NOW_2.1.cpp" "LAB2_HASHTABLE_NOW_2.1.h")

if (CMAKE_VERSION VERSION_GREATER 3.12)
  set_property(TARGET LAB2_HASHTABLE_NOW_2.1 PROPERTY CXX_STANDARD 20)
endif()

# TODO: Добавьте тесты и целевые объекты, если это необходимо.
