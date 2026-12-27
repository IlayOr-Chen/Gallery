#include "AlbumManager.h"
#include <iostream>
#include <windows.h>
#include "Constants.h"
#include "MyException.h"
#include "AlbumNotOpenException.h"

#define PAINT_PATH "mspaint.exe"
#define IRFANVIEW_64_PATH "C:\\Program Files\\IrfanView\\i_view64.exe"
#define IRFANVIEW_32_PATH "C:\\Program Files (x86)\\IrfanView\\i_view32.exe"

static HANDLE g_externalProcess = nullptr;

/*
This function handles CTRL+C console events - kills the external viewer if one is open
input: the control signal type from Windows
output: TRUE if the signal was handled, FALSE to fall back to default behavior
*/
BOOL WINAPI consoleCtrlHandler(DWORD ctrlType)
{
	if (ctrlType == CTRL_C_EVENT && g_externalProcess != nullptr)
	{
		TerminateProcess(g_externalProcess, 1);
		std::cout << "\nExternal program terminated by CTRL+C." << std::endl;
		return TRUE;
	}

	return FALSE;
}


AlbumManager::AlbumManager(IDataAccess& dataAccess) :
    m_dataAccess(dataAccess), m_nextPictureId(100), m_nextUserId(200)
{
	// Left empty
	m_dataAccess.open();
}

void AlbumManager::executeCommand(CommandType command) {
	try {
		AlbumManager::handler_func_t handler = m_commands.at(command);
		(this->*handler)();
	} catch (const std::out_of_range&) {
			throw MyException("Error: Invalid command[" + std::to_string(command) + "]\n");
	}
}

void AlbumManager::printHelp() const
{
	std::cout << "Supported Album commands:" << std::endl;
	std::cout << "*************************" << std::endl;
	
	for (const struct CommandGroup& group : m_prompts) {
		std::cout << group.title << std::endl;
		std::string space(".  ");
		for (const struct CommandPrompt& command : group.commands) {
			space = command.type < 10 ? ".   " : ".  ";

			std::cout << command.type << space << command.prompt << std::endl;
		}
		std::cout << std::endl;
	}
}


// ******************* Album ******************* 
void AlbumManager::createAlbum()
{
	std::string userIdStr = getInputFromConsole("Enter user id: ");
	int userId = std::stoi(userIdStr);
	if ( !m_dataAccess.doesUserExists(userId) ) {
		throw MyException("Error: Can't create album since there is no user with id [" + userIdStr+"]\n");
	}

	std::string name = getInputFromConsole("Enter album name - ");
	if ( m_dataAccess.doesAlbumExists(name,userId) ) {
		throw MyException("Error: Failed to create album, album with the same name already exists\n");
	}

	Album newAlbum(userId,name);
	m_dataAccess.createAlbum(newAlbum);

	std::cout << "Album [" << newAlbum.getName() << "] created successfully by user@" << newAlbum.getOwnerId() << std::endl;
}

void AlbumManager::openAlbum()
{
	if (isCurrentAlbumSet()) {
		closeAlbum();
	}

	std::string userIdStr = getInputFromConsole("Enter user id: ");
	int userId = std::stoi(userIdStr);
	if ( !m_dataAccess.doesUserExists(userId) ) {
		throw MyException("Error: Can't open album since there is no user with id @" + userIdStr + ".\n");
	}

	std::string name = getInputFromConsole("Enter album name - ");
	if ( !m_dataAccess.doesAlbumExists(name, userId) ) {
		throw MyException("Error: Failed to open album, since there is no album with name:"+name +".\n");
	}

	m_openAlbum = m_dataAccess.openAlbum(name);
    m_currentAlbumName = name;
	// success
	std::cout << "Album [" << name << "] opened successfully." << std::endl;
}

void AlbumManager::closeAlbum()
{
	refreshOpenAlbum();

	std::cout << "Album [" << m_openAlbum.getName() << "] closed successfully." << std::endl;
	m_dataAccess.closeAlbum(m_openAlbum);
	m_currentAlbumName = "";
}

void AlbumManager::deleteAlbum()
{
	std::string userIdStr = getInputFromConsole("Enter user id: ");
	int userId = std::stoi(userIdStr);
	if (!m_dataAccess.doesUserExists(userId)) {
		throw MyException("Error: There is no user with id @" + userIdStr +"\n");
	}

	std::string albumName = getInputFromConsole("Enter album name - ");
	if ( !m_dataAccess.doesAlbumExists(albumName, userId) ) {
		throw MyException("Error: Failed to delete album, since there is no album with name:" + albumName + ".\n");
	}

	// album exist, close album if it is opened
	if ( (isCurrentAlbumSet() ) &&
		 (m_openAlbum.getOwnerId() == userId && m_openAlbum.getName() == albumName) ) {

		closeAlbum();
	}

	m_dataAccess.deleteAlbum(albumName, userId);
	std::cout << "Album [" << albumName << "] @"<< userId <<" deleted successfully." << std::endl;
}

void AlbumManager::listAlbums()
{
	m_dataAccess.printAlbums();
}

void AlbumManager::listAlbumsOfUser()
{
	std::string userIdStr = getInputFromConsole("Enter user id: ");
	int userId = std::stoi(userIdStr);
	if (!m_dataAccess.doesUserExists(userId)) {
		throw MyException("Error: There is no user with id @" + userIdStr + "\n");
	}

	const User& user = m_dataAccess.getUser(userId);
	const std::list<Album>& albums = m_dataAccess.getAlbumsOfUser(user);

	std::cout << "Albums list of user@" << user.getId() << ":" << std::endl;
	std::cout << "-----------------------" << std::endl;

	for (const auto& album : albums) {
		std::cout <<"   + [" << album.getName() <<"] - created on "<< album.getCreationDate() << std::endl;
	}
}


// ******************* Picture ******************* 
void AlbumManager::addPictureToAlbum()
{
	refreshOpenAlbum();

	std::string picName = getInputFromConsole("Enter picture name: ");
	if (m_openAlbum.doesPictureExists(picName) ) {
		throw MyException("Error: Failed to add picture, picture with the same name already exists.\n");
	}
	
	Picture picture(++m_nextPictureId, picName);
	std::string picPath = getInputFromConsole("Enter picture path: ");
	picture.setPath(picPath);

	m_dataAccess.addPictureToAlbumByName(m_openAlbum.getName(), picture);

	std::cout << "Picture [" << picture.getId() << "] successfully added to Album [" << m_openAlbum.getName() << "]." << std::endl;
}

void AlbumManager::removePictureFromAlbum()
{
	refreshOpenAlbum();

	std::string picName = getInputFromConsole("Enter picture name: ");
	if ( !m_openAlbum.doesPictureExists(picName) ) {
		throw MyException("Error: There is no picture with name <" + picName + ">.\n");
	}
	
	auto picture = m_openAlbum.getPicture(picName);
	m_dataAccess.removePictureFromAlbumByName(m_openAlbum.getName(), picture.getName());
	std::cout << "Picture <" << picName << "> successfully removed from Album [" << m_openAlbum.getName() << "]." << std::endl;
}

void AlbumManager::listPicturesInAlbum()
{
	refreshOpenAlbum();

	std::cout << "List of pictures in Album [" << m_openAlbum.getName() 
			  << "] of user@" << m_openAlbum.getOwnerId() <<":" << std::endl;
	
	const std::list<Picture>& albumPictures = m_openAlbum.getPictures();
	for (auto iter = albumPictures.begin(); iter != albumPictures.end(); ++iter) {
		std::cout << "   + Picture [" << iter->getId() << "] - " << iter->getName() << 
			"\tLocation: [" << iter->getPath() << "]\tCreation Date: [" <<
				iter->getCreationDate() << "]\tTags: [" << iter->getTagsCount() << "]" << std::endl;
	}
	std::cout << std::endl;
}

/*
This function asks the user to select an external viewer program for opening a picture
input: none
output: the executable path of the chosen program
*/
std::string AlbumManager::selectExternalViewer()
{
	std::cout << "Choose an external program to open the picture:" << std::endl;
	std::cout << "1. Microsoft Paint" << std::endl;
	std::cout << "2. IrfanView" << std::endl;

	std::string choice = getInputFromConsole("Enter choice (1 or 2): ");

	if (choice == "1")
	{
		return PAINT_PATH;
	}
	else if (choice == "2")
	{
		if (fileExistsOnDisk(IRFANVIEW_64_PATH))
		{
			return IRFANVIEW_64_PATH;
		}
		if (fileExistsOnDisk(IRFANVIEW_32_PATH))
		{
			return IRFANVIEW_32_PATH;
		}
		throw MyException("Error: IrfanView was not found on this system.\n");
	}

	throw MyException("Error: Invalid program selection.\n");
}

/*
This function opens a picture in an external program using WinAPI and handles CTRL+C
input: none
output: none
*/
void AlbumManager::showPicture()
{
	refreshOpenAlbum();

	std::string picName = getInputFromConsole("Enter picture name: ");
	if (!m_openAlbum.doesPictureExists(picName))
	{
		throw MyException("Error: There is no picture with name <" + picName + ">.\n");
	}

	auto pic = m_openAlbum.getPicture(picName);
	if (!fileExistsOnDisk(pic.getPath()))
	{
		throw MyException("Error: Can't open <" + picName + "> since it doesnt exist on disk.\n");
	}

	// Read the file's last-write timestamp before launching the external editor
	WIN32_FILE_ATTRIBUTE_DATA beforeInfo;
	if (!GetFileAttributesExA(pic.getPath().c_str(), GetFileExInfoStandard, &beforeInfo))
	{
		throw MyException("Error: Failed to read picture file metadata (WinAPI error " + std::to_string(GetLastError()) + ").\n");
	}

	std::string viewerPath = selectExternalViewer();
	std::string command = "\"" + viewerPath + "\" \"" + pic.getPath() + "\"";
	// CreateProcessA requires a mutable char buffer for the command line
	std::vector<char> cmdLine(command.begin(), command.end());
	cmdLine.push_back('\0');

	// Initialize WinAPI process startup structures to zero before calling CreateProcessA
	STARTUPINFOA si;
	PROCESS_INFORMATION pi;
	ZeroMemory(&si, sizeof(si));
	si.cb = sizeof(si);
	ZeroMemory(&pi, sizeof(pi));

	// Register custom CTRL+C handler so CTRL+C closes only the external viewer, not Gallery
	if (!SetConsoleCtrlHandler(consoleCtrlHandler, TRUE))
	{
		throw MyException("Error: Failed to register CTRL+C handler.\n");
	}

	// Launch the external viewer as a new child process
	if (!CreateProcessA(
		nullptr,
		cmdLine.data(),
		nullptr,
		nullptr,
		FALSE,
		0,
		nullptr,
		nullptr,
		&si,
		&pi))
	{
		SetConsoleCtrlHandler(consoleCtrlHandler, FALSE);
		throw MyException("Error: Failed to launch external program (WinAPI error " + std::to_string(GetLastError()) + ").\n");
	}

	// Store process handle globally so consoleCtrlHandler can terminate it on CTRL+C
	g_externalProcess = pi.hProcess;
	std::cout << "Picture opened. Press CTRL+C to close the external program..." << std::endl;

	// Block until the external viewer exits or is terminated by CTRL+C
	WaitForSingleObject(pi.hProcess, INFINITE);

	// Restore default CTRL+C behavior and release OS process/thread handles
	g_externalProcess = nullptr;
	SetConsoleCtrlHandler(consoleCtrlHandler, FALSE);
	CloseHandle(pi.hProcess);
	CloseHandle(pi.hThread);

	// Compare last-write timestamps to detect whether the user modified the picture
	WIN32_FILE_ATTRIBUTE_DATA afterInfo;
	if (!GetFileAttributesExA(pic.getPath().c_str(), GetFileExInfoStandard, &afterInfo))
	{
		throw MyException("Error: Failed to check if picture was modified (WinAPI error " + std::to_string(GetLastError()) + ").\n");
	}

	if (CompareFileTime(&beforeInfo.ftLastWriteTime, &afterInfo.ftLastWriteTime) != 0)
	{
		std::cout << "Notice: Picture <" << picName << "> was modified by the external program." << std::endl;
	}
}

/*
This function toggles the Read-Only attribute of a picture file using WinAPI and bitwise operations
input: none
output: none
*/
void AlbumManager::changePicturePermission()
{
	refreshOpenAlbum();

	std::string picName = getInputFromConsole("Enter picture name: ");
	if (!m_openAlbum.doesPictureExists(picName))
	{
		throw MyException("Error: There is no picture with name <" + picName + ">.\n");
	}

	auto pic = m_openAlbum.getPicture(picName);
	if (!fileExistsOnDisk(pic.getPath()))
	{
		throw MyException("Error: Can't change permission of <" + picName + "> since it doesnt exist on disk.\n");
	}

	// Retrieve the current Windows file attribute bitmask
	DWORD attrs = GetFileAttributesA(pic.getPath().c_str());
	if (attrs == INVALID_FILE_ATTRIBUTES)
	{
		throw MyException("Error: Failed to get file attributes (WinAPI error " + std::to_string(GetLastError()) + ").\n");
	}

	// Check the Read-Only bit with bitwise AND, then toggle it without affecting other attribute bits
	bool isReadOnly = (attrs & FILE_ATTRIBUTE_READONLY) != 0;
	if (isReadOnly)
	{
		// Clear only the Read-Only bit (bitwise AND with inverted mask)
		attrs = attrs & ~FILE_ATTRIBUTE_READONLY;
	}
	else
	{
		// Set the Read-Only bit (bitwise OR)
		attrs = attrs | FILE_ATTRIBUTE_READONLY;
	}

	// Apply the updated attribute bitmask back to the file
	if (!SetFileAttributesA(pic.getPath().c_str(), attrs))
	{
		throw MyException("Error: Failed to update file attributes (WinAPI error " + std::to_string(GetLastError()) + ").\n");
	}

	std::cout << "Picture <" << picName << "> permission changed to "
		<< (isReadOnly ? "Read/Write" : "Read-Only") << "." << std::endl;
}

/*
This function copies a picture file on disk with a CopyOf_ prefix and adds it to the current album
input: none
output: none
*/
void AlbumManager::copyPicture()
{
	refreshOpenAlbum();

	std::string picName = getInputFromConsole("Enter picture name: ");
	if (!m_openAlbum.doesPictureExists(picName))
	{
		throw MyException("Error: There is no picture with name <" + picName + ">.\n");
	}

	std::string newPicName = "CopyOf_" + picName;
	if (m_openAlbum.doesPictureExists(newPicName))
	{
		throw MyException("Error: A copied picture with name <" + newPicName + "> already exists in this album.\n");
	}

	auto pic = m_openAlbum.getPicture(picName);
	std::string originalPath = pic.getPath();
	if (!fileExistsOnDisk(originalPath))
	{
		throw MyException("Error: Can't copy <" + picName + "> since it doesnt exist on disk.\n");
	}

	// build the new file path in the same directory with "CopyOf_" prefix
	size_t lastSlash = originalPath.find_last_of("\\/");
	std::string copyPath;
	if (lastSlash != std::string::npos)
	{
		copyPath = originalPath.substr(0, lastSlash + 1) + "CopyOf_" + originalPath.substr(lastSlash + 1);
	}
	else
	{
		copyPath = "CopyOf_" + originalPath;
	}

	// copy the file on disk first - only update the database if OS copy succeeded
	if (!CopyFileA(originalPath.c_str(), copyPath.c_str(), TRUE))
	{
		throw MyException("Error: Failed to copy picture on disk (WinAPI error " + std::to_string(GetLastError()) + ").\n");
	}

	Picture copiedPic(++m_nextPictureId, newPicName);
	copiedPic.setPath(copyPath);
	m_dataAccess.addPictureToAlbumByName(m_openAlbum.getName(), copiedPic);

	std::cout << "Picture <" << picName << "> copied successfully as <" << newPicName << ">." << std::endl;
}

/*
This function generates a mosaic version of a picture using mosaic.py via WinAPI
input: none
output: none
*/
void AlbumManager::createMosaic()
{
	refreshOpenAlbum();

	std::string picName = getInputFromConsole("Enter picture name: ");
	if (!m_openAlbum.doesPictureExists(picName))
	{
		throw MyException("Error: There is no picture with name <" + picName + ">.\n");
	}

	auto pic = m_openAlbum.getPicture(picName);
	std::string inputPath = pic.getPath();
	if (!fileExistsOnDisk(inputPath))
	{
		throw MyException("Error: Can't create mosaic for <" + picName + "> since it doesnt exist on disk.\n");
	}

	std::string outputName = getInputFromConsole("Enter output picture name: ");
	if (m_openAlbum.doesPictureExists(outputName))
	{
		throw MyException("Error: Picture with name <" + outputName + "> already exists in this album.\n");
	}

	std::string tilesDir = getInputFromConsole("Enter tiles folder path: ");

	// locate mosaic.py either in current working directory or under Gallery/
	std::string scriptPath = "mosaic.py";
	if (!fileExistsOnDisk(scriptPath))
	{
		scriptPath = "Gallery\\mosaic.py";
	}
	if (!fileExistsOnDisk(scriptPath))
	{
		throw MyException("Error: mosaic.py script was not found.\n");
	}

	// build output path in the same directory as the original picture
	size_t lastSlash = inputPath.find_last_of("\\/");
	std::string directory = (lastSlash != std::string::npos) ? inputPath.substr(0, lastSlash + 1) : "";
	std::string outputPath = directory + outputName + ".jpg";

	std::string command = "python \"" + scriptPath + "\" \"" + inputPath + "\" \"" + tilesDir + "\" \"" + outputPath + "\"";
	std::vector<char> cmdLine(command.begin(), command.end());
	cmdLine.push_back('\0');

	STARTUPINFOA si;
	PROCESS_INFORMATION pi;
	ZeroMemory(&si, sizeof(si));
	si.cb = sizeof(si);
	ZeroMemory(&pi, sizeof(pi));

	if (!CreateProcessA(
		nullptr,
		cmdLine.data(),
		nullptr,
		nullptr,
		FALSE,
		0,
		nullptr,
		nullptr,
		&si,
		&pi))
	{
		throw MyException("Error: Failed to run mosaic.py (WinAPI error " + std::to_string(GetLastError()) + ").\n");
	}

	WaitForSingleObject(pi.hProcess, INFINITE);

	DWORD exitCode = 1;
	GetExitCodeProcess(pi.hProcess, &exitCode);
	CloseHandle(pi.hProcess);
	CloseHandle(pi.hThread);

	if (exitCode != 0 || !fileExistsOnDisk(outputPath))
	{
		throw MyException("Error: Failed to generate mosaic image.\n");
	}

	Picture mosaicPic(++m_nextPictureId, outputName);
	mosaicPic.setPath(outputPath);
	m_dataAccess.addPictureToAlbumByName(m_openAlbum.getName(), mosaicPic);

	std::cout << "Mosaic picture <" << outputName << "> created and added to album [" << m_openAlbum.getName() << "]." << std::endl;
}

void AlbumManager::tagUserInPicture()
{
	refreshOpenAlbum();

	std::string picName = getInputFromConsole("Enter picture name: ");
	if ( !m_openAlbum.doesPictureExists(picName) ) {
		throw MyException("Error: There is no picture with name <" + picName + ">.\n");
	}
	
	Picture pic = m_openAlbum.getPicture(picName);
	
	std::string userIdStr = getInputFromConsole("Enter user id to tag: ");
	int userId = std::stoi(userIdStr);
	if ( !m_dataAccess.doesUserExists(userId) ) {
		throw MyException("Error: There is no user with id @" + userIdStr + "\n");
	}
	User user = m_dataAccess.getUser(userId);

	m_dataAccess.tagUserInPicture(m_openAlbum.getName(), pic.getName(), user.getId());
	std::cout << "User @" << userIdStr << " successfully tagged in picture <" << pic.getName() << "> in album [" << m_openAlbum.getName() << "]" << std::endl;
}

void AlbumManager::untagUserInPicture()
{
	refreshOpenAlbum();

	std::string picName = getInputFromConsole("Enter picture name: ");
	if (!m_openAlbum.doesPictureExists(picName)) {
		throw MyException("Error: There is no picture with name <" + picName + ">.\n");
	}

	Picture pic = m_openAlbum.getPicture(picName);

	std::string userIdStr = getInputFromConsole("Enter user id: ");
	int userId = stoi(userIdStr);
	if (!m_dataAccess.doesUserExists(userId)) {
		throw MyException("Error: There is no user with id @" + userIdStr + "\n");
	}
	User user = m_dataAccess.getUser(userId);

	if (! pic.isUserTagged(user)) {
		throw MyException("Error: The user was not tagged! \n");
	}

	m_dataAccess.untagUserInPicture(m_openAlbum.getName(), pic.getName(), user.getId());
	std::cout << "User @" << userIdStr << " successfully untagged in picture <" << pic.getName() << "> in album [" << m_openAlbum.getName() << "]" << std::endl;

}

void AlbumManager::listUserTags()
{
	refreshOpenAlbum();

	std::string picName = getInputFromConsole("Enter picture name: ");
	if ( !m_openAlbum.doesPictureExists(picName) ) {
		throw MyException("Error: There is no picture with name <" + picName + ">.\n");
	}
	auto pic = m_openAlbum.getPicture(picName); 

	const std::set<int> users = pic.getUserTags();

	if ( 0 == users.size() )  {
		throw MyException("Error: There is no user tegged in <" + picName + ">.\n");
	}

	std::cout << "Tagged users in picture <" << picName << ">:" << std::endl;
	for (const int user_id: users) {
		const User user = m_dataAccess.getUser(user_id);
		std::cout << user << std::endl;
	}
	std::cout << std::endl;

}


// ******************* User ******************* 
void AlbumManager::addUser()
{
	std::string name = getInputFromConsole("Enter user name: ");

	User user(++m_nextUserId,name);
	
	m_dataAccess.createUser(user);
	std::cout << "User " << name << " with id @" << user.getId() << " created successfully." << std::endl;
}


void AlbumManager::removeUser()
{
	// get user name
	std::string userIdStr = getInputFromConsole("Enter user id: ");
	int userId = std::stoi(userIdStr);
	if ( !m_dataAccess.doesUserExists(userId) ) {
		throw MyException("Error: There is no user with id @" + userIdStr + "\n");
	}
	const User& user = m_dataAccess.getUser(userId);

	// get the list of albums of the user
	const std::list<Album> userAlbumsList = m_dataAccess.getAlbumsOfUser(user);

	// delete each album of the user
	for (const auto& album : userAlbumsList)
	{
		m_dataAccess.deleteAlbum(album.getName(), userId);
	}

	if (isCurrentAlbumSet() && userId == m_openAlbum.getOwnerId()) {
		closeAlbum();
	}

	m_dataAccess.deleteUser(user);
	std::cout << "User @" << userId << " deleted successfully." << std::endl;
}

void AlbumManager::listUsers()
{
	m_dataAccess.printUsers();	
}

void AlbumManager::userStatistics()
{
	std::string userIdStr = getInputFromConsole("Enter user id: ");
	int userId = std::stoi(userIdStr);
	if ( !m_dataAccess.doesUserExists(userId) ) {
		throw MyException("Error: There is no user with id @" + userIdStr + "\n");
	}

	const User& user = m_dataAccess.getUser(userId);

	std::cout << "user @" << userId << " Statistics:" << std::endl << "--------------------" << std::endl <<
		"  + Count of Albums Owned: " << m_dataAccess.countAlbumsOwnedOfUser(user) << std::endl <<
		"  + Count of Albums Tagged: " << m_dataAccess.countAlbumsTaggedOfUser(user) << std::endl <<
		"  + Count of Tags: " << m_dataAccess.countTagsOfUser(user) << std::endl <<
		"  + Avarage Tags per Alboum: " << m_dataAccess.averageTagsPerAlbumOfUser(user) << std::endl;
}


// ******************* Queries ******************* 
void AlbumManager::topTaggedUser()
{
	const User& user = m_dataAccess.getTopTaggedUser();

	std::cout << "The top tagged user is: " << user.getName() << std::endl;
}

void AlbumManager::topTaggedPicture()
{
	const Picture& picture = m_dataAccess.getTopTaggedPicture();

	std::cout << "The top tagged picture is: " << picture.getName() << std::endl;
}

void AlbumManager::picturesTaggedUser()
{
	std::string userIdStr = getInputFromConsole("Enter user id: ");
	int userId = std::stoi(userIdStr);
	if ( !m_dataAccess.doesUserExists(userId) ) {
		throw MyException("Error: There is no user with id @" + userIdStr + "\n");
	}

	auto user = m_dataAccess.getUser(userId);

	auto taggedPictures = m_dataAccess.getTaggedPicturesOfUser(user);

	std::cout << "List of pictures that User@" << user.getId() << " tagged :" << std::endl;
	for (const Picture& picture: taggedPictures) {
		std::cout <<"   + "<< picture << std::endl;
	}
	std::cout << std::endl;
}


// ******************* Help & exit ******************* 
/*
This function closes the data access layer and exits the application
input: none
output: none
*/
void AlbumManager::exit()
{
	m_dataAccess.close();
	std::exit(EXIT_SUCCESS);
}

void AlbumManager::help()
{
	system("CLS");
	printHelp();
}

std::string AlbumManager::getInputFromConsole(const std::string& message)
{
	std::string input;
	do {
		std::cout << message;
		std::getline(std::cin, input);
	} while (input.empty());
	
	return input;
}

bool AlbumManager::fileExistsOnDisk(const std::string& filename)
{
	struct stat buffer;   
	return (stat(filename.c_str(), &buffer) == 0); 
}

void AlbumManager::refreshOpenAlbum() {
	if (!isCurrentAlbumSet()) {
		throw AlbumNotOpenException();
	}
    m_openAlbum = m_dataAccess.openAlbum(m_currentAlbumName);
}

bool AlbumManager::isCurrentAlbumSet() const
{
    return !m_currentAlbumName.empty();
}

const std::vector<struct CommandGroup> AlbumManager::m_prompts  = {
	{
		"Supported Albums Operations:\n----------------------------",
		{
			{ CREATE_ALBUM        , "Create album" },
			{ OPEN_ALBUM          , "Open album" },
			{ CLOSE_ALBUM         , "Close album" },
			{ DELETE_ALBUM        , "Delete album" },
			{ LIST_ALBUMS         , "List albums" },
			{ LIST_ALBUMS_OF_USER , "List albums of user" }
		}
	},
	{
		"Supported Album commands (when specific album is open):",
		{
			{ ADD_PICTURE    , "Add picture." },
			{ REMOVE_PICTURE , "Remove picture." },
			{ SHOW_PICTURE   , "Show picture." },
			{ LIST_PICTURES  , "List pictures." },
			{ TAG_USER					, "Tag user." },
			{ UNTAG_USER				, "Untag user." },
			{ LIST_TAGS					, "List tags." },
			{ CHANGE_PICTURE_PERMISSION	, "Change picture permission." },
			{ COPY_PICTURE				, "Copy picture." },
			{ CREATE_MOSAIC				, "Create mosaic." }
		}
	},
	{
		"Supported Users commands: ",
		{
			{ ADD_USER         , "Add user." },
			{ REMOVE_USER      , "Remove user." },
			{ LIST_OF_USER     , "List of users." },
			{ USER_STATISTICS  , "User statistics." },
		}
	},
	{
		"Supported Queries:",
		{
			{ TOP_TAGGED_USER      , "Top tagged user." },
			{ TOP_TAGGED_PICTURE   , "Top tagged picture." },
			{ PICTURES_TAGGED_USER , "Pictures tagged user." },
		}
	},
	{
		"Supported Operations:",
		{
			{ HELP , "Help (clean screen)" },
			{ EXIT , "Exit." },
		}
	}
};

const std::map<CommandType, AlbumManager::handler_func_t> AlbumManager::m_commands = {
	{ CREATE_ALBUM, &AlbumManager::createAlbum },
	{ OPEN_ALBUM, &AlbumManager::openAlbum },
	{ CLOSE_ALBUM, &AlbumManager::closeAlbum },
	{ DELETE_ALBUM, &AlbumManager::deleteAlbum },
	{ LIST_ALBUMS, &AlbumManager::listAlbums },
	{ LIST_ALBUMS_OF_USER, &AlbumManager::listAlbumsOfUser },
	{ ADD_PICTURE, &AlbumManager::addPictureToAlbum },
	{ REMOVE_PICTURE, &AlbumManager::removePictureFromAlbum },
	{ LIST_PICTURES, &AlbumManager::listPicturesInAlbum },
	{ SHOW_PICTURE, &AlbumManager::showPicture },
	{ TAG_USER, &AlbumManager::tagUserInPicture, },
	{ UNTAG_USER, &AlbumManager::untagUserInPicture },
	{ LIST_TAGS, &AlbumManager::listUserTags },
	{ CHANGE_PICTURE_PERMISSION, &AlbumManager::changePicturePermission },
	{ COPY_PICTURE, &AlbumManager::copyPicture },
	{ CREATE_MOSAIC, &AlbumManager::createMosaic },
	{ ADD_USER, &AlbumManager::addUser },
	{ REMOVE_USER, &AlbumManager::removeUser },
	{ LIST_OF_USER, &AlbumManager::listUsers },
	{ USER_STATISTICS, &AlbumManager::userStatistics },
	{ TOP_TAGGED_USER, &AlbumManager::topTaggedUser },
	{ TOP_TAGGED_PICTURE, &AlbumManager::topTaggedPicture },
	{ PICTURES_TAGGED_USER, &AlbumManager::picturesTaggedUser },
	{ HELP, &AlbumManager::help },
	{ EXIT, &AlbumManager::exit }
};
