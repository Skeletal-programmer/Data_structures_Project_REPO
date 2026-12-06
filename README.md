# Data_structures_Project_REPO

#student_name = Grady Coffey
# origin_airport = ANC
#token= A03

#build and run commands= 
g++ -std=c++17 -Wall -Wextra -pedantic week1_starter.cpp -o airport_project
./airport_project small_test.csv
./airport_project airports.csv
./airport_project missing.csv

Week 2:
Compile program: g++ -std=c++17 -Wall -Wextra -pedantic week2_airport.cpp -o airport_project.exe


Run with full dataset: ./airport_project.exe


Run with small test dataset: ./airport_project.exe small_test.csv


Example test: printf "ANC\nDTW\n" | ./airport_project.exe


Week 3:
Compile program: g++ -std=c++17 -Wall -Wextra -pedantic week2_airport.cpp -o airport_project.exe


Run with supplied dataset: ./airport_project.exe airports.csv


Run with small test dataset: ./airport_project.exe small_test.csv


Example test: printf "CDE\nKLM\n" | ./airport_project.exe small_test.csv

Run all 5 test cases: 

printf "CDE\nKLM\n" | ./airport_project.exe small_test.csv

printf "ABC\nEFG\n" | ./airport_project.exe small_test.csv

printf "CDE\nCDE\n" | ./airport_project.exe small_test.csv

printf "XXX\nCDE\nCDE\nKLM\n" | ./airport_project.exe small_test.csv

printf "CDE\nKLM\n" | ./airport_project.exe small_test.csv


#known issues= Failed to validate CSV header (fixed now), CSV parsing may need further changes if supplied dataset changes
#Above issues are resolved the main issue is the programmer makes poor personal decisions.


