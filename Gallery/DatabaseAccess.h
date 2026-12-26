#pragma once
#include <iostream>
#include "IDataAccess.h"
#include <list>
#include "Album.h"
#include "User.h"
#include "sqlite3.h"

#define DB_FILE_NAME "Gallery.VC.db"

int callbackOpenAlbum(void* data, int argc, char** argv, char** azColName);
int callbackIsExist(void* data, int argc, char** argv, char** azColName);
int callbackGetUserName(void* data, int argc, char** argv, char** azColName);
int callbackAllIDs(void* data, int argc, char** argv, char** azColName);
int callbackAlbumsNames(void* data, int argc, char** argv, char** azColName);
int callbackPicturesId(void* data, int argc, char** argv, char** azColName);
int callbackPictureList(void* data, int argc, char** argv, char** azColName);
int callbackPicture(void* data, int argc, char** argv, char** azColName);
int callbackGetAlbums(void* data, int argc, char** argv, char** azColName);
int callbackPrint(void* data, int argc, char** argv, char** azColName);
int callbackFirstValue(void* data, int argc, char** argv, char** azColName);

class DatabaseAccess : public IDataAccess
{
public:
	DatabaseAccess() = default;
	virtual ~DatabaseAccess();

	// album related
	const std::list<Album> getAlbums() override;
	const std::list<Album> getAlbumsOfUser(const User& user) override;
	void createAlbum(const Album& album) override;
	void deleteAlbum(const std::string& albumName, int userId) override;
	bool doesAlbumExists(const std::string& albumName, int userId) override;
	Album openAlbum(const std::string& albumName) override;
	void closeAlbum(Album& pAlbum) override;
	void printAlbums() override;

	// picture related
	void addPictureToAlbumByName(const std::string& albumName, const Picture& picture) override;
	void removePictureFromAlbumByName(const std::string& albumName, const std::string& pictureName) override;
	void tagUserInPicture(const std::string& albumName, const std::string& pictureName, int userId) override;
	void untagUserInPicture(const std::string& albumName, const std::string& pictureName, int userId) override;

	// user related
	void printUsers() override;
	User getUser(int userId) override;
	void createUser(User& user) override;
	void deleteUser(const User& user) override;
	bool doesUserExists(int userId) override;


	// user statistics
	int countAlbumsOwnedOfUser(const User& user) override;
	int countAlbumsTaggedOfUser(const User& user) override;
	int countTagsOfUser(const User& user) override;
	float averageTagsPerAlbumOfUser(const User& user) override;

	// queries
	User getTopTaggedUser() override;
	Picture getTopTaggedPicture() override;
	std::list<Picture> getTaggedPicturesOfUser(const User& user) override;

	bool open() override;
	void close() override;
	void clear() override;

private:
	sqlite3* _db = nullptr;

	bool sqliteExec(std::string sqlStatement);
};