#pragma once
#include <mysql.h>
#include "Models.h"

bool loginUser(MYSQL* conn, User& loggedInUser);
void menuKelolaPetugas(MYSQL* conn, const User& activeUser);