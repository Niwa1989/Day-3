cmake_minimum_required(VERSION 3.16)
project(TinyDB LANGUAGES CXX)
add_executable(tinydb tinydb.cpp)
target_compile_features(tinydb PRIVATE cxx_std_17)
