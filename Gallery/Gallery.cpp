#include <iostream>
#include <iomanip>
#include <string>
#include <ctime>
#include "MemoryAccess.h"
#include "AlbumManager.h"
#include "DatabaseAccess.h"


/*
This function gets a valid numeric command from the user
input: none
output: the command number entered by the user
*/
int getCommandNumberFromUser()
{
	std::string message("\nPlease enter any command(use number): ");
	std::string numericStr("0123456789");
	
	std::cout << message << std::endl;
	std::string input;
	std::getline(std::cin, input);
	
	while (std::cin.fail() || std::cin.eof() || input.find_first_not_of(numericStr) != std::string::npos) {

		std::cout << "Please enter a number only!" << std::endl;

		if (input.find_first_not_of(numericStr) == std::string::npos) {
			std::cin.clear();
		}

		std::cout << std::endl << message << std::endl;
		std::getline(std::cin, input);
	}
	
	return std::atoi(input.c_str());
}

/*
This function prints the system details (developer name, current date and time)
input: none
output: none
*/
void PrintSystemDetails()
{
	// get current time and date
	time_t now = time(0);
	tm* ltm = localtime(&now);

	std::cout << "Ilay Or-Chen\n"
		<< std::setfill('0') << std::setw(2) << ltm->tm_mday << "/"
		<< std::setw(2) << (ltm->tm_mon + 1) << "/"
		<< (ltm->tm_year + 1900) << std::endl;
	std::cout << std::setw(2) << ltm->tm_hour << ":"
		<< std::setw(2) << ltm->tm_min << ":"
		<< std::setw(2) << ltm->tm_sec << std::setfill(' ') << "\n" << std::endl;
}

int main(void)
{
	// initialization data access
	DatabaseAccess dataAccess;

	// initialize album manager
	AlbumManager albumManager(dataAccess);

	PrintSystemDetails();

	std::string albumName;
	std::cout << "Welcome to Gallery!" << std::endl;
	std::cout << "===================" << std::endl;
	std::cout << "Type " << HELP << " to a list of all supported commands" << std::endl;
	
	do {
		int commandNumber = getCommandNumberFromUser();
		
		try	{
			albumManager.executeCommand(static_cast<CommandType>(commandNumber));
		} catch (std::exception& e) {	
			std::cout << e.what() << std::endl;
		}
	} 
	while (true);
}


