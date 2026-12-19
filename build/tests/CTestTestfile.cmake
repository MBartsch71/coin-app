# CMake generated Testfile for 
# Source directory: /home/blackeagle/projects/coin-app/tests
# Build directory: /home/blackeagle/projects/coin-app/build/tests
# 
# This file includes the relevant testing commands required for 
# testing this directory and lists subdirectories to be tested as well.
add_test([=[e2e]=] "/home/blackeagle/projects/coin-app/tests/run_with_env.sh" "/home/blackeagle/projects/coin-app/config/.env.test" "/home/blackeagle/projects/coin-app/build/tests/e2e_tests")
set_tests_properties([=[e2e]=] PROPERTIES  WORKING_DIRECTORY "/home/blackeagle/projects/coin-app/build/tests" _BACKTRACE_TRIPLES "/home/blackeagle/projects/coin-app/tests/CMakeLists.txt;28;add_test;/home/blackeagle/projects/coin-app/tests/CMakeLists.txt;0;")
add_test([=[integration]=] "/home/blackeagle/projects/coin-app/tests/run_with_env.sh" "/home/blackeagle/projects/coin-app/config/.env.test" "/home/blackeagle/projects/coin-app/build/tests/integration_tests")
set_tests_properties([=[integration]=] PROPERTIES  WORKING_DIRECTORY "/home/blackeagle/projects/coin-app/build/tests" _BACKTRACE_TRIPLES "/home/blackeagle/projects/coin-app/tests/CMakeLists.txt;48;add_test;/home/blackeagle/projects/coin-app/tests/CMakeLists.txt;0;")
subdirs("../_deps/cpr-build")
