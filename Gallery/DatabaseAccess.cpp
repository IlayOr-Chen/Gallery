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
	return std::list<Album>();
}

const std::list<Album> DatabaseAccess::getAlbumsOfUser(const User& user)
{
	return std::list<Album>();
}

void DatabaseAccess::createAlbum(const Album& album)
{
}

void DatabaseAccess::deleteAlbum(const std::string& albumName, int userId)
{
	std::string sqlStatement = "DELETE FROM ALBUMS WHERE NAME = '" + albumName + "' AND USER_ID = " + std::to_string(userId) + ";";

	sqliteExec(sqlStatement);
}

bool DatabaseAccess::doesAlbumExists(const std::string& albumName, int userId)
{
	return false;
}

Album DatabaseAccess::openAlbum(const std::string& albumName)
{
	return Album();
}

void DatabaseAccess::closeAlbum(Album& pAlbum){}

void DatabaseAccess::printAlbums()
{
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
	
	int res = sqlite3_exec(_db, sqlStatement.c_str(), callbackTagAndUntag, &pictureId, nullptr);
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

	int res = sqlite3_exec(_db, sqlStatement.c_str(), callbackTagAndUntag, &pictureId, nullptr);
	if (res != SQLITE_OK)
	{
		return;
	}

	sqlStatement = "DELETE FROM TAGS WHERE PICTURE_ID = " + std::to_string(pictureId) + " AND USER_ID = " + std::to_string(userId) + ";";
	sqliteExec(sqlStatement);
}

void DatabaseAccess::printUsers()
{
}

User DatabaseAccess::getUser(int userId)
{
	return User();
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
	return false;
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

int callbackTagAndUntag(void* data, int argc, char** argv, char** azColName)
{
	data = argv[0];

	return 0;
}