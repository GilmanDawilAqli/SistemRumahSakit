#pragma once
#include <mysql.h>
#include "Models.h"

void tambahPasien(MYSQL* conn, const User& activeUser);
void lihatDaftarPasien(MYSQL* conn);
void updateDataPasien(MYSQL* conn);
void hapusDataPasien(MYSQL* conn);