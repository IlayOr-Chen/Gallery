#include "DatabaseAccess.h"
#include "MyException.h"
#include <io.h>
#include <vector>

// call back function for open Album
int callbackOpenAlbum(void* data, int argc, char** argv, char** azColName)
{
	Album* album = static_cast<Album*>(data);

	for (int i = 0; i < argc; i++)
	{
		if (std::string(azColName[i]) == "NAME")
		{
			album->setName(argv[i]);
		}
		else if (std::string(azColName[i]) == "CREATION_DATE")
		{
			album->setCreationDate(argv[i]);
		}
		else if (std::string(azColName[i]) == "USER_ID")
		{
			album->setOwner(atoi(argv[i]));
		}
	}

	return 0;
}

// call back function for check if there is a result from the select statement - check if is exist
int callbackIsExist(void* data, int argc, char** argv, char** azColName)
{
	bool* isExist = static_cast<bool*>(data);

	if (argc > 0)
	{
		*isExist = true;
	}

	return 0;
}

// call back function to get the username
int callbackGetUserName(void* data, int argc, char** argv, char** azColName)
{
	std::string* name = static_cast<std::string*>(data);

	if (argc > 0)
	{
		*name = argv[0];
	}

	return 0;
}

// call back function to get the first value 
int callbackFirstValue(void* data, int argc, char** argv, char** azColName)
{
	int* num = static_cast<int*>(data);

	if (argc > 0)
	{
		*num = atoi(argv[0]);
	}

	return 0;
}

// call back function to print 
int callbackPrint(void* data, int argc, char** argv, char** azColName)
{
	for (int i = 0; i < argc; i++)
	{
		std::cout << azColName[i] << " = " << argv[i];

		if (i % 2 == 0)
		{
			std::cout << " , ";
		}
		else
		{
			std::cout << "\n";
		}
	}

	return 0;
}

// call back function to get all the albums
int callbackGetAlbums(void* data, int argc, char** argv, char** azColName)
{
	std::list<Album>* albums = static_cast<std::list<Album>*>(data);
	Album album(-1, "-", "-");

	for (int i = 0; i < argc; i++)
	{
		if (std::string(azColName[i]) == "NAME")
		{
			album.setName(argv[i]);
		}
		else if (std::string(azColName[i]) == "CREATION_DATE")
		{
			album.setCreationDate(argv[i]);
		}
		else if (std::string(azColName[i]) == "USER_ID")
		{
			album.setOwner(atoi(argv[i]));
		}
	}

	albums->push_back(album);

	return 0;
}

// call back function for picture
int callbackPicture(void* data, int argc, char** argv, char** azColName)
{
	Picture* picture = static_cast<Picture*>(data);

	for (int i = 0; i < argc; i++)
	{
		if (std::string(azColName[i]) == "NAME")
		{
			picture->setName(argv[i]);
		}
		else if (std::string(azColName[i]) == "CREATION_DATE")
		{
			picture->setCreationDate(argv[i]);
		}
		else if (std::string(azColName[i]) == "LOCATION")
		{
			picture->setPath(argv[i]);
		}
		else if (std::string(azColName[i]) == "ID")
		{
			picture->setId(atoi(argv[i]));
		}
	}

	return 0;
}

// call back function to get all the pictures
int callbackPictureList(void* data, int argc, char** argv, char** azColName)
{
	std::list<Picture>* picturesList = static_cast<std::list<Picture>*>(data);
	Picture picture(-1, "-", "-", "-");

	for (int i = 0; i < argc; i++)
	{
		if (std::string(azColName[i]) == "NAME")
		{
			picture.setName(argv[i]);
		}
		else if (std::string(azColName[i]) == "CREATION_DATE")
		{
			picture.setCreationDate(argv[i]);
		}
		else if (std::string(azColName[i]) == "LOCATION")
		{
			picture.setPath(argv[i]);
		}
		else if (std::string(azColName[i]) == "ID")
		{
			picture.setId(atoi(argv[i]));
		}
	}

	picturesList->push_back(picture);

	return 0;
}

// call back function to get the picture id
int callbackPicturesId(void* data, int argc, char** argv, char** azColName)
{
	std::vector<int>* picturesId = static_cast<std::vector<int>*>(data);

	for (int i = 0; i < argc; i++)
	{
		picturesId->push_back(std::stoi(argv[i]));
	}

	return 0;
}

// call back function to get all the albums names
int callbackAlbumsNames(void* data, int argc, char** argv, char** azColName)
{
	std::vector<std::string>* albumsNames = static_cast<std::vector<std::string>*>(data);

	for (int i = 0; i < argc; i++)
	{
		albumsNames->push_back(argv[i]);
	}

	return 0;
}

// call back function to get all the ids
int callbackAllIDs(void* data, int argc, char** argv, char** azColName)
{
	std::vector<int>* listID = static_cast<std::vector<int>*>(data);
	int i = 0;

	for (i = 0; i < argc; i++)
	{
		listID->push_back(atoi(argv[i]));
	}

	return 0;
}

/*
This function open the database and if its isn't exist, create tables
input: none
output: true - if its succeeded, false - otherwise.
*/
bool DatabaseAccess::open()
{
	std::string dbFileName = DB_FILE_NAME;

	int file_exist = _access(dbFileName.c_str(), 0);

	int res = sqlite3_open(dbFileName.c_str(), &_db);

	if (res != SQLITE_OK)
	{
		_db = nullptr;
		std::cout << "Failed to open DB" << std::endl;
		return false;
	}

	// if the file isn't exist, create the neccessery tables
	if (file_exist != 0)
	{
		// USERS Table:
		std::string sqlStatement = R"(
			CREATE TABLE USERS (
			ID INTEGER PRIMARY KEY AUTOINCREMENT NOT NULL, 
			NAME TEXT NOT NULL);
			)";

		if (!sqliteExec(sqlStatement))
		{
			std::cout << "USERS table wasn't created\n";
			return false;
		}

		//ALBUMS Table:
		sqlStatement = R"(
			CREATE TABLE ALBUMS (
			ID INTEGER PRIMARY KEY AUTOINCREMENT NOT NULL, 
			NAME TEXT NOT NULL,
			CREATION_DATE TEXT NOT NULL, 
			USER_ID INTEGER NOT NULL, 
			FOREIGN KEY (USER_ID) REFERENCES USERS(ID));
			)";

		if (!sqliteExec(sqlStatement))
		{
			std::cout << "ALBUMS table wasn't created\n";
			return false;
		}

		//PICTURES Table:
		sqlStatement = R"(
			CREATE TABLE PICTURES (
			ID INTEGER PRIMARY KEY AUTOINCREMENT NOT NULL, 
			NAME TEXT NOT NULL,
			LOCATION TEXT NOT NULL,
			CREATION_DATE TEXT NOT NULL, 
			ALBUM_ID INTEGER NOT NULL, 
			FOREIGN KEY (ALBUM_ID) REFERENCES ALBUMS(ID));
			)";

		if (!sqliteExec(sqlStatement))
		{
			std::cout << "PICTURES table wasn't created\n";
			return false;
		}

		//TAGS Table:
		sqlStatement = R"(
			CREATE TABLE TAGS (
			ID INTEGER PRIMARY KEY AUTOINCREMENT NOT NULL, 
			PICTURE_ID INTEGER NOT NULL, 
			USER_ID INTEGER NOT NULL, 
			FOREIGN KEY (PICTURE_ID) REFERENCES PICTURES(ID),
			FOREIGN KEY (USER_ID) REFERENCES USERS(ID));
			)";

		if (!sqliteExec(sqlStatement))
		{
			std::cout << "TAGS table wasn't created\n";
			return false;
		}
	}

	return true;
}

/*
Destructor - closes the database connection if it is still open
input: none
output: none
*/
DatabaseAccess::~DatabaseAccess()
{
	close();
}

/*
This function execute the given sql statement in the database
input: the sql statement to be executed
output: true - if its succeeded, false - otherwise.
*/
bool DatabaseAccess::sqliteExec(std::string sqlStatement)
{
	char* errMessage = nullptr;
	int res = sqlite3_exec(_db, sqlStatement.c_str(), nullptr, nullptr, &errMessage);

	if (res != SQLITE_OK)
	{
		std::cout << "ERROR SQLITE: " << errMessage << "\n";
		sqlite3_free(errMessage);
		return false;
	}
	return true;
}

/*
This function closes the database connection
input: none
output: none
*/
void DatabaseAccess::close()
{
	if (_db != nullptr)
	{
		sqlite3_close(_db);
		_db = nullptr;
	}
}

/*
This function deletes the database file from disk
input: none
output: none
*/
void DatabaseAccess::clear()
{
	close();
	remove(DB_FILE_NAME);
}
 
// return all the albums in the database
const std::list<Album> DatabaseAccess::getAlbums()
{
	std::list<Album> albums;

	std::string sqlStatement = "SELECT * FROM ALBUMS;";

	int res = sqlite3_exec(_db, sqlStatement.c_str(), callbackGetAlbums, &albums, nullptr);
	if (res != SQLITE_OK)
	{
		std::cerr << "ERROR at getAlbums function" << std::endl;
	}

	return albums;
}

// return all the albums o the given user
// input: the user to return his albums
const std::list<Album> DatabaseAccess::getAlbumsOfUser(const User& user)
{
	std::list<Album> albums;

	std::string sqlStatement = "SELECT * FROM ALBUMS WHERE USER_ID = " + std::to_string(user.getId()) + ";";

	int res = sqlite3_exec(_db, sqlStatement.c_str(), callbackGetAlbums, &albums, nullptr);
	if (res != SQLITE_OK)
	{
		std::cerr << "ERROR at getAlbumsOfUser function" << std::endl;
	}

	return albums;
}

// insert the given album into the database
// input: the given album to be inserted
void DatabaseAccess::createAlbum(const Album& album)
{
	std::string sqlStatement = "INSERT INTO ALBUMS (NAME, CREATION_DATE, USER_ID) VALUES ('" + album.getName() + "', '" + album.getCreationDate() + "', " + std::to_string(album.getOwnerId()) + ");";
	sqliteExec(sqlStatement);
}

// delete the given album
// input: the name of the album to be deleted and the id of the user that own the album
void DatabaseAccess::deleteAlbum(const std::string& albumName, int userId)
{
	int albumId = 0, i = 0;
	std::vector<int> picturesId;

	// get the album id of the album to be deleted:
	std::string sqlStatement = "SELECT ID FROM ALBUMS WHERE NAME = '" + albumName + "' AND USER_ID = " + std::to_string(userId) + ";";
	int res = sqlite3_exec(_db, sqlStatement.c_str(), callbackFirstValue, &albumId, nullptr);
	if (res != SQLITE_OK)
	{
		std::cerr << "ERROR at deleteAlbum function" << std::endl;
		return;
	}

	// get the id of all the pictures in the album to be deleted:
	sqlStatement = "SELECT ID FROM PICTURES WHERE ALBUM_ID = " + std::to_string(albumId) + ";";
	res = sqlite3_exec(_db, sqlStatement.c_str(), callbackPicturesId, &picturesId, nullptr);
	if (res != SQLITE_OK)
	{
		std::cerr << "ERROR at deleteAlbum function" << std::endl;
		return;
	}

	// delete all the tags of the pictures in the album and the pictures in the given albums 
	for (i = 0; i < picturesId.size(); i++)
	{
		sqlStatement = "DELETE FROM TAGS WHERE PICTURE_ID = " + std::to_string(picturesId[i]) + ";";
		sqliteExec(sqlStatement);

		sqlStatement = "DELETE FROM PICTURES WHERE ID = " + std::to_string(picturesId[i]) + ";";
		sqliteExec(sqlStatement);
	}

	// delete the given album
	sqlStatement = "DELETE FROM ALBUMS WHERE ID = " + std::to_string(albumId) + ";";
	sqliteExec(sqlStatement);
}

// check if the given album exist in the database
// input: the name of the album to be checked and the id of the user that own the album
bool DatabaseAccess::doesAlbumExists(const std::string& albumName, int userId)
{
	bool isExist = false;

	std::string sqlStatement = "SELECT * FROM Albums WHERE NAME = '" + albumName + "' AND USER_ID = " + std::to_string(userId) + ";";
	int res = sqlite3_exec(_db, sqlStatement.c_str(), callbackIsExist, &isExist, nullptr);
	if (res != SQLITE_OK)
	{
		std::cerr << "ERROR at doesAlbumExists function" << std::endl;
	}

	return isExist;
}

/*
This function loads an album, its pictures, and their user tags from the database
input: the name of the album to open
output: the loaded Album object
*/
Album DatabaseAccess::openAlbum(const std::string& albumName)
{
	Album album(-1, "-", "-");
	int albumId = 0;

	std::string sqlStatement = "SELECT * FROM ALBUMS WHERE NAME = '" + albumName + "';";
	int res = sqlite3_exec(_db, sqlStatement.c_str(), callbackOpenAlbum, &album, nullptr);
	if (res != SQLITE_OK)
	{
		std::cerr << "ERROR at openAlbum function" << std::endl;
		return album;
	}

	// get the album id in order to load its pictures
	sqlStatement = "SELECT ID FROM ALBUMS WHERE NAME = '" + albumName + "';";
	res = sqlite3_exec(_db, sqlStatement.c_str(), callbackFirstValue, &albumId, nullptr);
	if (res != SQLITE_OK)
	{
		std::cerr << "ERROR at openAlbum function" << std::endl;
		return album;
	}

	// load all pictures belonging to this album
	std::list<Picture> pictures;
	sqlStatement = "SELECT * FROM PICTURES WHERE ALBUM_ID = " + std::to_string(albumId) + ";";
	res = sqlite3_exec(_db, sqlStatement.c_str(), callbackPictureList, &pictures, nullptr);
	if (res != SQLITE_OK)
	{
		std::cerr << "ERROR at openAlbum function" << std::endl;
		return album;
	}

	// load all tags for each picture and add the picture to the album
	for (auto& picture : pictures)
	{
		std::vector<int> taggedUsers;
		sqlStatement = "SELECT USER_ID FROM TAGS WHERE PICTURE_ID = " + std::to_string(picture.getId()) + ";";
		res = sqlite3_exec(_db, sqlStatement.c_str(), callbackAllIDs, &taggedUsers, nullptr);
		if (res == SQLITE_OK)
		{
			for (int userId : taggedUsers)
			{
				picture.tagUser(userId);
			}
		}

		album.addPicture(picture);
	}

	return album;
}

// close the given album
void DatabaseAccess::closeAlbum(Album& pAlbum){}

// print all the albums
void DatabaseAccess::printAlbums()
{
	std::cout << "Albums list:\n-----------\n";

	std::string sqlStatement = "SELECT * FROM Albums;";
	int res = sqlite3_exec(_db, sqlStatement.c_str(), callbackPrint, nullptr, nullptr);
	if (res != SQLITE_OK)
	{
		std::cerr << "ERROR at printAlbums function" << std::endl;
		return;
	}
}

/*
This function inserts a picture and its tags into the given album
input: album name and picture object
output: none
*/
void DatabaseAccess::addPictureToAlbumByName(const std::string& albumName, const Picture& picture)
{
	int albumId = 0;

	// get the id of the album
	std::string sqlStatement = "SELECT ID FROM ALBUMS WHERE NAME = '" + albumName + "';";

	int res = sqlite3_exec(_db, sqlStatement.c_str(), callbackFirstValue, &albumId, nullptr);
	if (res != SQLITE_OK)
	{
		std::cerr << "ERROR at addPictureToAlbumByName function" << std::endl;
		return;
	}

	// insert into pictures table (let SQLite auto-generate the ID)
	sqlStatement = "INSERT INTO PICTURES (NAME, LOCATION, CREATION_DATE, ALBUM_ID) VALUES ('" + picture.getName() + "', '" + picture.getPath() + "', '" + picture.getCreationDate() + "', " + std::to_string(albumId) + ");";

	if (!sqliteExec(sqlStatement))
	{
		return;
	}

	int insertedPictureId = static_cast<int>(sqlite3_last_insert_rowid(_db));

	// add the tags of the users in the picture
	std::set<int> usersTags = picture.getUserTags();
	for (auto itr = usersTags.begin(); itr != usersTags.end(); ++itr)
	{
		sqlStatement = "INSERT INTO TAGS (PICTURE_ID, USER_ID) VALUES (" + std::to_string(insertedPictureId) + ", " + std::to_string(*itr) + ");";

		sqliteExec(sqlStatement);
	}
}

// delete the given picture from the given album
void DatabaseAccess::removePictureFromAlbumByName(const std::string& albumName, const std::string& pictureName)
{
	int albumId = 0, i = 0, pictureId = 0;

	// get the id of the album
	std::string sqlStatement = "SELECT ID FROM ALBUMS WHERE NAME = '" + albumName + "';";

	int res = sqlite3_exec(_db, sqlStatement.c_str(), callbackFirstValue, &albumId, nullptr);
	if (res != SQLITE_OK)
	{
		std::cerr << "ERROR at removePictureFromAlbumByName function" << std::endl;
		return ;
	}

	//get pictureId
	sqlStatement = "SELECT ID FROM PICTURES WHERE NAME = '" + pictureName + "' AND ALBUM_ID = " + std::to_string(albumId) + ";";

	res = sqlite3_exec(_db, sqlStatement.c_str(), callbackFirstValue, &pictureId, nullptr);
	if (res != SQLITE_OK)
	{
		std::cerr << "ERROR at removePictureFromAlbumByName function" << std::endl;
		return ;
	}

	// remove the tags of the users in the picture
	sqlStatement = "DELETE FROM TAGS WHERE PICTURE_ID = " + std::to_string(pictureId) + ";";

	sqliteExec(sqlStatement);

	// remove the picture
	sqlStatement = "DELETE FROM PICTURES WHERE ID = " + std::to_string(pictureId) + ";";

	sqliteExec(sqlStatement);
}

// tag the given user in the given picture and album
void DatabaseAccess::tagUserInPicture(const std::string& albumName, const std::string& pictureName, int userId)
{
	// get the ID of the picture:
	int pictureId = 0;
	std::string sqlStatement = "SELECT PICTURES.ID FROM PICTURES INNER JOIN ALBUMS ON PICTURES.ALBUM_ID = ALBUMS.ID WHERE ALBUMS.NAME = '" + albumName + "' AND PICTURES.NAME = '" + pictureName + "';";
	
	int res = sqlite3_exec(_db, sqlStatement.c_str(), callbackFirstValue, &pictureId, nullptr);
	if (res != SQLITE_OK)
	{
		std::cerr << "ERROR at tagUserInPicture function" << std::endl;
		return;
	}

	sqlStatement = "INSERT INTO TAGS (PICTURE_ID, USER_ID) VALUES (" + std::to_string(pictureId) + ", " + std::to_string(userId) + ");";
	sqliteExec(sqlStatement);
}

// untag the given user in the given picture and album
void DatabaseAccess::untagUserInPicture(const std::string& albumName, const std::string& pictureName, int userId)
{
	// get the ID of the picture:
	int pictureId = 0;
	std::string sqlStatement = "SELECT PICTURES.ID FROM PICTURES INNER JOIN ALBUMS ON PICTURES.ALBUM_ID = ALBUMS.ID WHERE ALBUMS.NAME = '" + albumName + "' AND PICTURES.NAME = '" + pictureName + "';";

	int res = sqlite3_exec(_db, sqlStatement.c_str(), callbackFirstValue, &pictureId, nullptr);
	if (res != SQLITE_OK)
	{
		std::cerr << "ERROR at untagUserInPicture function" << std::endl;
		return;
	}

	sqlStatement = "DELETE FROM TAGS WHERE PICTURE_ID = " + std::to_string(pictureId) + " AND USER_ID = " + std::to_string(userId) + ";";
	sqliteExec(sqlStatement);
}

// print all the users in the database
void DatabaseAccess::printUsers()
{
	std::string sqlStatement = "SELECT * FROM USERS;";

	std::cout << "Users list:\n-----------\n";

	int res = sqlite3_exec(_db, sqlStatement.c_str(), callbackPrint, nullptr, nullptr);
	if (res != SQLITE_OK)
	{
		std::cerr << "ERROR at printUsers function" << std::endl;
		return;
	}
}

// return a user by the given userId
User DatabaseAccess::getUser(int userId)
{
	std::string userName;
	std::string sqlStatement = "SELECT NAME FROM USERS WHERE ID = " + std::to_string(userId) + ";";

	int res = sqlite3_exec(_db, sqlStatement.c_str(), callbackGetUserName, &userName, nullptr);
	if (res != SQLITE_OK)
	{
		std::cerr << "ERROR at getUser function" << std::endl;
	}
	
	return User(userId, userName);
}

/*
This function inserts a new user into the database and updates its ID
input: reference to the User object to insert
output: none
*/
void DatabaseAccess::createUser(User& user)
{
	std::string sqlStatement = "INSERT INTO USERS (NAME) VALUES ('" + user.getName() + "');";
	if (sqliteExec(sqlStatement))
	{
		user.setId(static_cast<int>(sqlite3_last_insert_rowid(_db)));
	}
}

/*
This function deletes a user, their albums, and all of their tags from the database
input: the User object to delete
output: none
*/
void DatabaseAccess::deleteUser(const User& user)
{
	std::vector<std::string> albumsNames;

	std::string sqlStatement = "SELECT NAME FROM ALBUMS WHERE USER_ID = " + std::to_string(user.getId()) + ";";

	int res = sqlite3_exec(_db, sqlStatement.c_str(), callbackAlbumsNames, &albumsNames, nullptr);
	if (res != SQLITE_OK)
	{
		std::cerr << "ERROR at deleteUser function" << std::endl;
		return;
	}

	for (size_t i = 0; i < albumsNames.size(); i++)
	{
		deleteAlbum(albumsNames[i], user.getId());
	}

	// remove any remaining tags of this user in other users' pictures
	sqlStatement = "DELETE FROM TAGS WHERE USER_ID = " + std::to_string(user.getId()) + ";";
	sqliteExec(sqlStatement);

	sqlStatement = "DELETE FROM USERS WHERE ID = " + std::to_string(user.getId()) + ";";
	sqliteExec(sqlStatement);
}

// check if the given user Id exist in the database
bool DatabaseAccess::doesUserExists(int userId)
{
	bool isExist = false;
	std::string sqlStatement = "SELECT * FROM USERS WHERE ID = " + std::to_string(userId) + ";";

	int res = sqlite3_exec(_db, sqlStatement.c_str(), callbackIsExist, &isExist, nullptr);
	if (res != SQLITE_OK)
	{
		std::cerr << "ERROR at doesUserExists function" << std::endl;
	}

	return isExist;
}

// count how many albums the given user owned
int DatabaseAccess::countAlbumsOwnedOfUser(const User& user)
{
	int numOfAlbums = 0;

	std::string sqlStatement = "SELECT COUNT(*) FROM ALBUMS WHERE USER_ID = " + std::to_string(user.getId()) + ";";

	int res = sqlite3_exec(_db, sqlStatement.c_str(), callbackFirstValue, &numOfAlbums, nullptr);
	if (res != SQLITE_OK)
	{
		std::cerr << "ERROR at countAlbumsOwnedOfUser function" << std::endl;
		return -1;
	}

	return numOfAlbums;
}

// count how many albums the given user tagged in
int DatabaseAccess::countAlbumsTaggedOfUser(const User& user)
{
	int numOfAlbum = 0;
	std::string sqlStatement = "SELECT COUNT(DISTINCT ALBUM_ID) FROM TAGS INNER JOIN PICTURES ON TAGS.PICTURE_ID = PICTURES.ID WHERE USER_ID = " + std::to_string(user.getId()) + ";";

	int res = sqlite3_exec(_db, sqlStatement.c_str(), callbackFirstValue, &numOfAlbum, nullptr);
	if (res != SQLITE_OK)
	{
		std::cerr << "ERROR at countAlbumsTaggedOfUser function" << std::endl;
		return -1;
	}

	return numOfAlbum;
}

// count how many times the user tagged
int DatabaseAccess::countTagsOfUser(const User& user)
{
	int numOfTags = 0;

	std::string sqlStatement = "SELECT COUNT(*) FROM TAGS WHERE USER_ID = " + std::to_string(user.getId()) + ";";

	int res = sqlite3_exec(_db, sqlStatement.c_str(), callbackFirstValue, &numOfTags, nullptr);
	if (res != SQLITE_OK)
	{
		std::cerr << "ERROR at countTagsOfUser function" << std::endl;
		return -1;
	}

	return numOfTags;
}

/*
This function calculates the average number of tags per album for the given user
input: the User object
output: average tags per tagged album as a float
*/
float DatabaseAccess::averageTagsPerAlbumOfUser(const User& user)
{
	int numOfAlbumsTaggedOfUser = countAlbumsTaggedOfUser(user);
	int numOfTagsOfUser = countTagsOfUser(user);
	float avg = 0.0f;

	if (numOfAlbumsTaggedOfUser != 0)
	{
		avg = static_cast<float>(numOfTagsOfUser) / static_cast<float>(numOfAlbumsTaggedOfUser);
	}

	return avg;
}

/*
This function returns the user with the highest number of tags
input: none
output: the top tagged User object
*/
User DatabaseAccess::getTopTaggedUser()
{
	int userId = 0;
	std::string username;

	// get the id of the user that was tagged the most
	std::string sqlStatement = "SELECT USER_ID FROM TAGS GROUP BY USER_ID ORDER BY COUNT(*) DESC LIMIT 1;";
	int res = sqlite3_exec(_db, sqlStatement.c_str(), callbackFirstValue, &userId, nullptr);
	if (res != SQLITE_OK)
	{
		std::cerr << "ERROR at getTopTaggedUser function" << std::endl;
	}

	if (userId == 0)
	{
		throw MyException("There isn't any tagged user.");
	}

	// get the name of the user that was tagged the most
	sqlStatement = "SELECT NAME FROM USERS WHERE ID = " + std::to_string(userId) + ";";
	res = sqlite3_exec(_db, sqlStatement.c_str(), callbackGetUserName, &username, nullptr);
	if (res != SQLITE_OK)
	{
		std::cerr << "ERROR at getTopTaggedUser function" << std::endl;
	}

	return User(userId, username);
}

/*
This function returns the picture with the highest number of tags
input: none
output: the top tagged Picture object
*/
Picture DatabaseAccess::getTopTaggedPicture()
{
	int pictureId = 0;
	Picture topTaggedPicture(-1, "-", "-", "-");

	// get the id of the picture that was tagged the most
	std::string sqlStatement = "SELECT PICTURE_ID FROM TAGS GROUP BY PICTURE_ID ORDER BY COUNT(*) DESC LIMIT 1;";
	int res = sqlite3_exec(_db, sqlStatement.c_str(), callbackFirstValue, &pictureId, nullptr);
	if (res != SQLITE_OK)
	{
		std::cerr << "ERROR at getTopTaggedPicture function" << std::endl;
	}

	if (pictureId == 0)
	{
		throw MyException("There isn't any tagged picture.");
	}

	// get the picture details
	sqlStatement = "SELECT ID, NAME, LOCATION, CREATION_DATE FROM PICTURES WHERE ID = " + std::to_string(pictureId) + ";";
	res = sqlite3_exec(_db, sqlStatement.c_str(), callbackPicture, &topTaggedPicture, nullptr);
	if (res != SQLITE_OK)
	{
		std::cerr << "ERROR at getTopTaggedPicture function" << std::endl;
	}

	return topTaggedPicture;
}

// return the pictures the given user tagged in
std::list<Picture> DatabaseAccess::getTaggedPicturesOfUser(const User& user)
{
	std::list<Picture> TaggedPicturesOfUser;

	// get the name of the user that tagged the most
	std::string sqlStatement = "SELECT * FROM TAGS INNER JOIN PICTURES ON PICTURE_ID = PICTURES.ID WHERE USER_ID = " + std::to_string(user.getId()) + ";";
	int res = sqlite3_exec(_db, sqlStatement.c_str(), callbackPictureList, &TaggedPicturesOfUser, nullptr);
	if (res != SQLITE_OK)
	{
		std::cerr << "ERROR at getTaggedPicturesOfUser function" << std::endl;
	}

	return TaggedPicturesOfUser;
}