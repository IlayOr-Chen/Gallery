#include "DatabaseAccess.h"
#include <io.h>
#include <vector>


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

int callbackIsExist(void* data, int argc, char** argv, char** azColName)
{
	bool* isExist = static_cast<bool*>(data);

	if (argc > 0)
	{
		*isExist = true;
	}

	return 0;
}

int callbackGetUserName(void* data, int argc, char** argv, char** azColName)
{
	std::string* name = static_cast<std::string*>(data);

	if (argc > 0)
	{
		*name = argv[0];
	}

	return 0;
}


int callbackFirstValue(void* data, int argc, char** argv, char** azColName)
{
	int* num = static_cast<int*>(data);

	if (argc > 0)
	{
		*num = atoi(argv[0]);
	}

	return 0;
}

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

int callbackPicturesId(void* data, int argc, char** argv, char** azColName)
{
	std::vector<int>* picturesId = static_cast<std::vector<int>*>(data);

	for (int i = 0; i < argc; i++)
	{
		picturesId->push_back(std::stoi(argv[i]));
	}

	return 0;
}

int callbackAlbumsNames(void* data, int argc, char** argv, char** azColName)
{
	std::vector<std::string>* albumsNames = static_cast<std::vector<std::string>*>(data);

	for (int i = 0; i < argc; i++)
	{
		albumsNames->push_back(argv[i]);
	}

	return 0;
}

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
	std::list<Album> albums;

	std::string sqlStatement = "SELECT * FROM ALBUMS;";

	sqlite3_exec(_db, sqlStatement.c_str(), callbackGetAlbums, &albums, nullptr);

	return albums;
}

const std::list<Album> DatabaseAccess::getAlbumsOfUser(const User& user)
{
	std::list<Album> albums;

	std::string sqlStatement = "SELECT * FROM ALBUMS WHERE USER_ID = " + std::to_string(user.getId()) + ";";

	sqlite3_exec(_db, sqlStatement.c_str(), callbackGetAlbums, &albums, nullptr);

	return albums;
}

void DatabaseAccess::createAlbum(const Album& album)
{
	std::string sqlStatement = "INSERT INTO ALBUMS (NAME, CREATION_DATE, USER_ID) VALUES ('" + album.getName() + "', '" + album.getCreationDate() + "', " + std::to_string(album.getOwnerId()) + ");";
	sqliteExec(sqlStatement);
}

void DatabaseAccess::deleteAlbum(const std::string& albumName, int userId)
{
	int albumId = 0, i = 0;
	std::vector<int> picturesId;
	// get the album id of the album to be deleted:
	std::string sqlStatement = "SELECT ID FROM ALBUMS WHERE NAME = '" + albumName + "' AND USER_ID = " + std::to_string(userId) + ";";

	sqlite3_exec(_db, sqlStatement.c_str(), callbackFirstValue, &albumId, nullptr);

	// get the id of all the pictures in the album to be deleted:
	sqlStatement = "SELECT ID FROM PICTURES WHERE ALBUM_ID = " + std::to_string(albumId) + ";";

	sqlite3_exec(_db, sqlStatement.c_str(), callbackPicturesId, &picturesId, nullptr);

	for (i = 0; i < picturesId.size(); i++)
	{
		sqlStatement = "DELETE FROM TAGS WHERE PICTURE_ID = " + std::to_string(picturesId[i]) + ";";

		sqliteExec(sqlStatement);

		sqlStatement = "DELETE FROM PICTURES WHERE ID = " + std::to_string(picturesId[i]) + ";";

		sqliteExec(sqlStatement);
	}

	sqlStatement = "DELETE FROM ALBUMS WHERE WHERE ID = " + std::to_string(albumId) + ";";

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
	Album album(-1, "-", "-");
	std::string sqlStatement = "SELECT * FROM Albums WHERE NAME = '" + albumName + "';";

	sqlite3_exec(_db, sqlStatement.c_str(), callbackOpenAlbum, &album, nullptr);

	return album;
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
	int albumId = 0;

	// get the id of the album
	std::string sqlStatement = "SELECT ID FROM ALBUMS WHERE NAME = '" + albumName + "';";

	sqlite3_exec(_db, sqlStatement.c_str(), callbackFirstValue, &albumId, nullptr);

	// insert into pictures table the given picture
	sqlStatement = "INSERT INTO PICTURES (ID, NAME, LOCATION, CREATION_DATE, ALBUM_ID) VALUES (" + std::to_string(picture.getId()) + ", '" + picture.getName() + "', '" + picture.getPath() + "', '" + picture.getCreationDate() + "', " + std::to_string(albumId) + ");";

	sqliteExec(sqlStatement);

	// add the tags of the users in the picture
	std::set<int> usersTags = picture.getUserTags();
	for (auto itr = usersTags.begin(); itr != usersTags.end(); ++itr)
	{
		// insert into pictures table the given picture
		sqlStatement = "INSERT INTO TAGS (PICTURE_ID, USER_ID) VALUES (" + std::to_string(picture.getId()) + ", " + std::to_string(*itr) + ");";

		sqliteExec(sqlStatement);
	}
}

void DatabaseAccess::removePictureFromAlbumByName(const std::string& albumName, const std::string& pictureName)
{
	int albumId = 0, i = 0, pictureId = 0;

	// get the id of the album
	std::string sqlStatement = "SELECT ID FROM ALBUMS WHERE NAME = '" + albumName + "';";

	sqlite3_exec(_db, sqlStatement.c_str(), callbackFirstValue, &albumId, nullptr);

	//get pictureId
	sqlStatement = "SELECT ID FROM PICTURES WHERE NAME = '" + pictureName + "' AND ALBUM_ID = " + std::to_string(albumId) + ";";

	sqlite3_exec(_db, sqlStatement.c_str(), callbackFirstValue, &pictureId, nullptr);

	// remove the tags of the users in the picture
	sqlStatement = "DELETE FROM TAGS WHERE PICTURE_ID = " + std::to_string(pictureId) + ";";

	sqliteExec(sqlStatement);

	// remove the picture
	sqlStatement = "DELETE FROM PICTURES WHERE PICTURE_ID = " + std::to_string(pictureId) + ";";

	sqliteExec(sqlStatement);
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

	sqlite3_exec(_db, sqlStatement.c_str(), callbackGetUserName, &userName, nullptr);
	
	return User(userId, userName);
}

void DatabaseAccess::createUser(User& user)
{
	std::string sqlStatement = "INSERT INTO USERS (ID, NAME) VALUES (" + std::to_string(user.getId()) + ", '" + user.getName() + "');";
	sqliteExec(sqlStatement);
}

void DatabaseAccess::deleteUser(const User& user)
{
	int i = 0;
	std::vector<std::string> albumsNames;

	std::string sqlStatement = "SELECT NAME FROM ALBUMS WHERE USER_ID = " + std::to_string(user.getId()) + ";";

	sqlite3_exec(_db, sqlStatement.c_str(), callbackPicturesId, &albumsNames, nullptr);

	for (i = 0; i < albumsNames.size(); i++)
	{
		deleteAlbum(albumsNames[i], user.getId());
	}

	sqlStatement = "DELETE FROM USERS WHERE ID = " + std::to_string(user.getId()) + " AND NAME = '" + user.getName() + "';";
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
	int numOfAlbums = 0;

	std::string sqlStatement = "SELECT COUNT(*) FROM ALBUMS WHERE USER_ID = " + std::to_string(user.getId()) + ";";

	sqlite3_exec(_db, sqlStatement.c_str(), callbackFirstValue, &numOfAlbums, nullptr);

	return numOfAlbums;
}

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

int DatabaseAccess::countTagsOfUser(const User& user)
{
	int numOfTags = 0;

	std::string sqlStatement = "SELECT COUNT(*) FROM TAGS WHERE USER_ID = " + std::to_string(user.getId()) + ";";

	sqlite3_exec(_db, sqlStatement.c_str(), callbackFirstValue, &numOfTags, nullptr);

	return numOfTags;
}

float DatabaseAccess::averageTagsPerAlbumOfUser(const User& user)
{
	int numOfAlbumsTaggedOfUser = countAlbumsTaggedOfUser(user), numOfTagsOfUser = countTagsOfUser(user), avg = 0;

	if (numOfAlbumsTaggedOfUser != 0)
	{
		avg = numOfTagsOfUser / numOfAlbumsTaggedOfUser;
	}

	return float(avg);
}

User DatabaseAccess::getTopTaggedUser()
{
	int userId = 0;
	std::string username;

	// get the id of the user that tagged the most
	std::string sqlStatement = "SELECT USER_ID FROM TAGS GROUP BY USER_ID ORDER BY COUNT(*) DESC LIMIT 1;";
	sqlite3_exec(_db, sqlStatement.c_str(), callbackFirstValue, &userId, nullptr);

	// get the name of the user that tagged the most
	sqlStatement = "SELECT NAME FROM USERS WHERE ID = " + std::to_string(userId) + ";";
	sqlite3_exec(_db, sqlStatement.c_str(), callbackGetUserName, &username, nullptr);

	return User(userId, username);
}

Picture DatabaseAccess::getTopTaggedPicture()
{
	int pictureId = 0;
	Picture topTaggedPicture(-1, "-", "-", "-");

	// get the id of the user that tagged the most
	std::string sqlStatement = "SELECT * FROM TAGS GROUP BY PICTURE_ID ORDER BY COUNT(*) DESC LIMIT 1;";
	sqlite3_exec(_db, sqlStatement.c_str(), callbackFirstValue, &pictureId, nullptr);

	// get the name of the user that tagged the most
	sqlStatement = "SELECT ID, NAME, LOCATION, CREATION_DATE FROM PICTURES WHERE ID = " + std::to_string(pictureId) + ";";
	sqlite3_exec(_db, sqlStatement.c_str(), callbackPicture, &topTaggedPicture, nullptr);

	return topTaggedPicture;
}

std::list<Picture> DatabaseAccess::getTaggedPicturesOfUser(const User& user)
{
	std::list<Picture> TaggedPicturesOfUser;

	// get the name of the user that tagged the most
	std::string sqlStatement = "SELECT * FROM TAGS INNER JOIN PICTURES ON PICTURE_ID = PICTURES.ID WHERE USER_ID = " + std::to_string(user.getId()) + ";";
	sqlite3_exec(_db, sqlStatement.c_str(), callbackPictureList, &TaggedPicturesOfUser, nullptr);

	return TaggedPicturesOfUser;
}



