#include "DatabaseAccess.h"
#include <io.h>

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

bool DatabaseAccess::sqliteExec(std::string sqlStatement)
{
	char* errMessage = nullptr;
	int res = sqlite3_exec(_db, sqlStatement.c_str(), nullptr, nullptr, &errMessage);

	if (res != SQLITE_OK)
	{
		return false;
	}
	return true;
}

void DatabaseAccess::close()
{
	sqlite3_close(_db);
	_db = nullptr;
}

void DatabaseAccess::clear()
{
	remove(DB_FILE_NAME);
}

const std::list<Album> DatabaseAccess::getAlbums()
{
	std::string sqlStatement = "SELECT * FROM ALBUMS;";

	sqlite3_exec(_db, sqlStatement.c_str(), callbackGetAlbums, nullptr, nullptr);

	return this->_albums;
}

const std::list<Album> DatabaseAccess::getAlbumsOfUser(const User& user)
{
	return std::list<Album>();
}

void DatabaseAccess::createAlbum(const Album& album)
{
	std::string sqlStatement = "INSERT INTO ALBUMS (NAME, CREATION_DATE, USER_ID) VALUES ('" + album.getName() + "', '" + album.getCreationDate() + "', " + std::to_string(album.getOwnerId()) + ");";
	sqliteExec(sqlStatement);
}

void DatabaseAccess::deleteAlbum(const std::string& albumName, int userId)
{
	int albumId = 0;
	// get the album id:
	std::string sqlStatement = "SELECT ID FROM ALBUMS WHERE NAME = '" + albumName + "' AND USER_ID = " + std::to_string(userId) + ";";

	sqlite3_exec(_db, sqlStatement.c_str(), callbackFirstValue, &albumId, nullptr);

	// get the 
	std::string sqlStatement = "SELECT ID FROM ALBUMS WHERE NAME = '" + albumName + "' AND USER_ID = " + std::to_string(userId) + ";";

	sqlite3_exec(_db, sqlStatement.c_str(), callbackFirstValue, &albumId, nullptr);

	std::string sqlStatement = "DELETE FROM TAGS WHERE NAME = '" + albumName + "' AND USER_ID = " + std::to_string(userId) + ";";

	sqliteExec(sqlStatement);

	std::string sqlStatement = "DELETE FROM ALBUMS WHERE NAME = '" + albumName + "' AND USER_ID = " + std::to_string(userId) + ";";

	sqliteExec(sqlStatement);
}

bool DatabaseAccess::doesAlbumExists(const std::string& albumName, int userId)
{
	bool isExist = false;
	std::string sqlStatement = "SELECT * FROM Albums WHERE NAME = '" + albumName + "' AND USER_ID = " + std::to_string(userId) + ";";

	sqlite3_exec(_db, sqlStatement.c_str(), callbackIsExist, &isExist, nullptr);

	return isExist;
}

Album DatabaseAccess::openAlbum(const std::string& albumName)
{
	return Album();
}

void DatabaseAccess::closeAlbum(Album& pAlbum){}

void DatabaseAccess::printAlbums()
{
	std::string sqlStatement = "SELECT * FROM Albums;";

	std::cout << "Albums list:\n-----------\n";

	sqlite3_exec(_db, sqlStatement.c_str(), callbackPrint, nullptr, nullptr);
}

void DatabaseAccess::addPictureToAlbumByName(const std::string& albumName, const Picture& picture)
{
}

void DatabaseAccess::removePictureFromAlbumByName(const std::string& albumName, const std::string& pictureName)
{
}

void DatabaseAccess::tagUserInPicture(const std::string& albumName, const std::string& pictureName, int userId)
{
	// get the ID of the picture:
	int pictureId = 0;
	std::string sqlStatement = "SELECT PICTURES.ID FROM PICTURES INNER JOIN ALBUMS ON PICTURES.ALBUM_ID = ALBUMS.ID WHERE ALBUMS.NAME = '" + albumName + "' AND PICTURES.NAME = '" + pictureName + "';";
	
	int res = sqlite3_exec(_db, sqlStatement.c_str(), callbackFirstValue, &pictureId, nullptr);
	if (res != SQLITE_OK) 
	{
		return;
	}

	sqlStatement = "INSERT INTO TAGS (PICTURE_ID, USER_ID) VALUES (" + std::to_string(pictureId) + ", " + std::to_string(userId) + ");";
	sqliteExec(sqlStatement);
}

void DatabaseAccess::untagUserInPicture(const std::string& albumName, const std::string& pictureName, int userId)
{
	// get the ID of the picture:
	int pictureId = 0;
	std::string sqlStatement = "SELECT PICTURES.ID FROM PICTURES INNER JOIN ALBUMS ON PICTURES.ALBUM_ID = ALBUMS.ID WHERE ALBUMS.NAME = '" + albumName + "' AND PICTURES.NAME = '" + pictureName + "';";

	int res = sqlite3_exec(_db, sqlStatement.c_str(), callbackFirstValue, &pictureId, nullptr);
	if (res != SQLITE_OK)
	{
		return;
	}

	sqlStatement = "DELETE FROM TAGS WHERE PICTURE_ID = " + std::to_string(pictureId) + " AND USER_ID = " + std::to_string(userId) + ";";
	sqliteExec(sqlStatement);
}

void DatabaseAccess::printUsers()
{
	std::string sqlStatement = "SELECT * FROM USERS;";

	std::cout << "Users list:\n-----------\n";

	sqlite3_exec(_db, sqlStatement.c_str(), callbackPrint, nullptr, nullptr);
}

User DatabaseAccess::getUser(int userId)
{
	std::string userName;
	std::string sqlStatement = "SELECT NAME FROM USERS WHERE ID = " + std::to_string(userId) + ";";

	sqlite3_exec(_db, sqlStatement.c_str(), callbackFirstValue, &userName, nullptr);
	
	return User(userId, userName);
}

void DatabaseAccess::createUser(User& user)
{
	std::string sqlStatement = "INSERT INTO USERS (ID, NAME) VALUES (" + std::to_string(user.getId()) + ", '" + user.getName() + "');";
	sqliteExec(sqlStatement);
}

void DatabaseAccess::deleteUser(const User& user)
{
	std::string sqlStatement = "DELETE FROM USERS WHERE ID = " + std::to_string(user.getId()) + " AND NAME = '" + user.getName() + "';";
	sqliteExec(sqlStatement);
}

bool DatabaseAccess::doesUserExists(int userId)
{
	bool isExist = false;
	std::string sqlStatement = "SELECT * FROM USERS WHERE ID = " + std::to_string(userId) + ";";

	sqlite3_exec(_db, sqlStatement.c_str(), callbackIsExist, &isExist, nullptr);

	return isExist;
}

int DatabaseAccess::countAlbumsOwnedOfUser(const User& user)
{
	return 0;
}

int DatabaseAccess::countAlbumsTaggedOfUser(const User& user)
{
	return 0;
}

int DatabaseAccess::countTagsOfUser(const User& user)
{
	return 0;
}

float DatabaseAccess::averageTagsPerAlbumOfUser(const User& user)
{
	return 0.0f;
}

User DatabaseAccess::getTopTaggedUser()
{
	return User();
}

Picture DatabaseAccess::getTopTaggedPicture()
{
	return Picture();
}

std::list<Picture> DatabaseAccess::getTaggedPicturesOfUser(const User& user)
{
	return std::list<Picture>();
}

int DatabaseAccess::callbackIsExist(void* data, int argc, char** argv, char** azColName)
{
	bool* isExist = static_cast<bool*>(data);

	if (argc > 0)
	{
		*isExist = true;
	}

	return 0;
}

int DatabaseAccess::callbackFirstValue(void* data, int argc, char** argv, char** azColName)
{
	if (argc > 0)
	{
		data = argv[0];
	}

	return 0;
}

int DatabaseAccess::callbackPrint(void* data, int argc, char** argv, char** azColName)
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

int DatabaseAccess::callbackGetAlbums(void* data, int argc, char** argv, char** azColName)
{
	Album album;

	for (int i = 0; i < argc; i++) {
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

		_albums.push_back(album);
	}

	return 0;
}