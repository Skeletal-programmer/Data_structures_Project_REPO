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

#known issues= Failed to validate CSV header (fixed now), CSV parsing may need further changes if supplied dataset changes


