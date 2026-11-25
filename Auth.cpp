#include "Auth.h"
#include "Database.h"
#include <iostream>
#include <iomanip>
#include <string>

using namespace std;

static string pilihJabatanPetugas() {
    cout << "\nPilih Jabatan / Hak Akses Rute:\n";
    cout << "1. Admin Pendaftaran (Rute 1: Pelayanan Pasien)\n";
    cout << "2. Perawat / Triase  (Rute 1: Pelayanan Pasien)\n";
    cout << "3. Dokter Poli       (Rute 1: Pelayanan Pasien)\n";
    cout << "4. Apoteker/Farmasi  (Rute 1: Pelayanan Pasien)\n";
    cout << "5. Super Admin       (Rute 2: Role Khusus CRUD Petugas)\n";
    int pilihanRole = inputAngka("Pilihan (1-5): ");

    switch (pilihanRole) {
    case 1: return "Admin Pendaftaran";
    case 2: return "Perawat";
    case 3: return "Dokter";
    case 4: return "Farmasi";
    case 5: return "Super Admin";
    default: return "Admin Pendaftaran";
    }
}

static bool isUsernameExist(MYSQL* conn, const string& username) {
    string query = "SELECT id FROM users WHERE username = '" + escapeString(conn, username) + "' LIMIT 1";
    if (mysql_query(conn, query.c_str()) != 0) return true;

    MYSQL_RES* res = mysql_store_result(conn);
    bool exists = (res && mysql_num_rows(res) > 0);
    if (res) mysql_free_result(res);
    return exists;
}

bool loginUser(MYSQL* conn, User& loggedInUser) {
    system("cls");
    cout << "==========================================\n";
    cout << "        LOGIN SISTEM RUMAH SAKIT          \n";
    cout << "==========================================\n";

    string uname, rawPass;
    cout << "Username : ";
    getline(cin, uname);
    cout << "Password : ";
    rawPass = inputPassword();

    string hashedPass = sha256(rawPass);

    string query = "SELECT id, username, nama_lengkap, role FROM users WHERE username = '" +
        escapeString(conn, uname) + "' AND password = '" +
        hashedPass + "' LIMIT 1";

    if (mysql_query(conn, query.c_str()) != 0) {
        cerr << "\n[Query Error] " << mysql_error(conn) << "\n";
        return false;
    }

    MYSQL_RES* res = mysql_store_result(conn);
    if (res && mysql_num_rows(res) > 0) {
        MYSQL_ROW row = mysql_fetch_row(res);
        loggedInUser.id = stoi(row[0]);
        loggedInUser.username = row[1];
        loggedInUser.namaLengkap = row[2];
        loggedInUser.role = row[3];
        mysql_free_result(res);
        return true;
    }

    if (res) mysql_free_result(res);
    return false;
}


// RUTE 2: CRUD AKUN PETUGAS (KHUSUS ROLE 'Super Admin')
static void tambahAkunPetugas(MYSQL* conn) {
    system("cls");
    cout << "==========================================\n";
    cout << "        TAMBAH AKUN PETUGAS BARU          \n";
    cout << "==========================================\n";

    string namaLengkap, username, rawPassword, role;
    cout << "Nama Lengkap & Gelar : ";
    getline(cin, namaLengkap);

    while (true) {
        cout << "Username             : ";
        getline(cin, username);
        if (username.empty()) continue;
        if (isUsernameExist(conn, username)) {
            cout << "[!] Username sudah terdaftar, pilih yang lain.\n";
        }
        else {
            break;
        }
    }

    cout << "Password             : ";
    rawPassword = inputPassword();
    string hashedPassword = sha256(rawPassword);
    role = pilihJabatanPetugas();

    string query = "INSERT INTO users (username, password, nama_lengkap, role) VALUES ('" +
        escapeString(conn, username) + "', '" +
        hashedPassword + "', '" +
        escapeString(conn, namaLengkap) + "', '" +
        escapeString(conn, role) + "')";

    if (mysql_query(conn, query.c_str()) == 0) {
        cout << "\n[+] Akun petugas berhasil dibuat dengan hak akses: " << role << "\n";
    }
    else {
        cout << "\n[!] Gagal menyimpan akun: " << mysql_error(conn) << "\n";
    }
    system("pause");
}

static void lihatDaftarPetugas(MYSQL* conn) {
    system("cls");
    cout << "======================================================================================\n";
    cout << "                          DAFTAR AKUN PETUGAS RUMAH SAKIT                             \n";
    cout << "======================================================================================\n";

    string query = "SELECT id, username, nama_lengkap, role, created_at FROM users ORDER BY id ASC";
    if (mysql_query(conn, query.c_str()) != 0) {
        cout << "[Query Error] " << mysql_error(conn) << "\n";
        system("pause");
        return;
    }

    MYSQL_RES* res = mysql_store_result(conn);
    if (!res || mysql_num_rows(res) == 0) {
        cout << "[i] Belum ada data petugas.\n";
        if (res) mysql_free_result(res);
        system("pause");
        return;
    }

    cout << left
        << setw(6) << "ID"
        << setw(18) << "Username"
        << setw(28) << "Nama Lengkap & Gelar"
        << setw(20) << "Jabatan / Role"
        << setw(20) << "Terdaftar" << "\n";
    cout << string(92, '-') << "\n";

    MYSQL_ROW row;
    while ((row = mysql_fetch_row(res))) {
        cout << left
            << setw(6) << (row[0] ? row[0] : "-")
            << setw(18) << (row[1] ? row[1] : "-")
            << setw(28) << (row[2] ? string(row[2]).substr(0, 26) : "-")
            << setw(20) << (row[3] ? row[3] : "-")
            << setw(20) << (row[4] ? row[4] : "-") << "\n";
    }

    mysql_free_result(res);
    cout << string(92, '-') << "\n";
    system("pause");
}

static void updateAkunPetugas(MYSQL* conn) {
    system("cls");
    cout << "==================================================\n";
    cout << "            UPDATE DATA AKUN PETUGAS              \n";
    cout << "==================================================\n";

    int targetId = inputAngka("Masukkan ID Petugas yang akan diubah: ");

    string cekQuery = "SELECT username, nama_lengkap, role FROM users WHERE id = " + to_string(targetId) + " LIMIT 1";
    if (mysql_query(conn, cekQuery.c_str()) != 0) {
        cout << "[Query Error] " << mysql_error(conn) << "\n";
        system("pause");
        return;
    }

    MYSQL_RES* res = mysql_store_result(conn);
    if (!res || mysql_num_rows(res) == 0) {
        cout << "\n[!] Petugas dengan ID " << targetId << " tidak ditemukan.\n";
        if (res) mysql_free_result(res);
        system("pause");
        return;
    }

    MYSQL_ROW row = mysql_fetch_row(res);
    cout << "\nData Petugas Ditemukan:\n";
    cout << "Username     : " << row[0] << "\n";
    cout << "Nama Lengkap : " << row[1] << "\n";
    cout << "Jabatan      : " << row[2] << "\n";
    mysql_free_result(res);

    cout << "\nPilih Perubahan:\n";
    cout << "1. Ubah Nama Lengkap & Jabatan (Role)\n";
    cout << "2. Reset Password Petugas\n";
    int pil = inputAngka("Pilihan (1-2): ");

    string updateQuery;
    if (pil == 1) {
        string namaBaru;
        cout << "Nama Lengkap & Gelar Baru: ";
        getline(cin, namaBaru);
        string roleBaru = pilihJabatanPetugas();

        updateQuery = "UPDATE users SET nama_lengkap = '" + escapeString(conn, namaBaru) +
            "', role = '" + escapeString(conn, roleBaru) +
            "' WHERE id = " + to_string(targetId);
    }
    else if (pil == 2) {
        cout << "Masukkan Password Baru: ";
        string passBaru = inputPassword();
        string hashedPass = sha256(passBaru);

        updateQuery = "UPDATE users SET password = '" + hashedPass +
            "' WHERE id = " + to_string(targetId);
    }
    else {
        cout << "[!] Perubahan dibatalkan.\n";
        system("pause");
        return;
    }

    if (mysql_query(conn, updateQuery.c_str()) == 0) {
        cout << "\n[+] Data akun petugas ID " << targetId << " berhasil diperbarui!\n";
    }
    else {
        cout << "\n[!] Gagal memperbarui akun: " << mysql_error(conn) << "\n";
    }
    system("pause");
}

static void hapusAkunPetugas(MYSQL* conn, const User& activeUser) {
    system("cls");
    cout << "==================================================\n";
    cout << "              HAPUS AKUN PETUGAS                  \n";
    cout << "==================================================\n";

    int targetId = inputAngka("Masukkan ID Petugas yang akan dihapus: ");

    if (targetId == activeUser.id) {
        cout << "\n[!] Aksi Ditolak: Anda tidak dapat menghapus akun yang sedang aktif login!\n";
        system("pause");
        return;
    }

    string cekQuery = "SELECT username, nama_lengkap, role FROM users WHERE id = " + to_string(targetId) + " LIMIT 1";
    if (mysql_query(conn, cekQuery.c_str()) != 0) {
        cout << "[Query Error] " << mysql_error(conn) << "\n";
        system("pause");
        return;
    }

    MYSQL_RES* res = mysql_store_result(conn);
    if (!res || mysql_num_rows(res) == 0) {
        cout << "\n[!] Petugas dengan ID " << targetId << " tidak ditemukan.\n";
        if (res) mysql_free_result(res);
        system("pause");
        return;
    }

    MYSQL_ROW row = mysql_fetch_row(res);
    cout << "\nDetail Akun Petugas:\n";
    cout << "Username : " << row[0] << "\n";
    cout << "Nama     : " << row[1] << "\n";
    cout << "Jabatan  : " << row[2] << "\n";
    mysql_free_result(res);

    string konfirmasi;
    cout << "\nYakin ingin menghapus akun petugas ini secara permanen? (Y/N): ";
    getline(cin, konfirmasi);

    if (konfirmasi == "Y" || konfirmasi == "y") {
        string delQuery = "DELETE FROM users WHERE id = " + to_string(targetId);
        if (mysql_query(conn, delQuery.c_str()) == 0) {
            cout << "\n[+] Akun petugas berhasil dihapus.\n";
        }
        else {
            cout << "\n[!] Gagal menghapus akun: " << mysql_error(conn) << "\n";
        }
    }
    else {
        cout << "\n[i] Penghapusan dibatalkan.\n";
    }
    system("pause");
}

void menuKelolaPetugas(MYSQL* conn, const User& activeUser) {
    if (activeUser.role != "Super Admin") {
        cout << "\n[!] Akses Ditolak: Rute ini hanya untuk role khusus (Super Admin).\n";
        system("pause");
        return;
    }

    int pilihan;
    do {
        system("cls");
        cout << "==================================================\n";
        cout << "  RUTE 2: MANAJEMEN AKUN PETUGAS (SUPER ADMIN)    \n";
        cout << "==================================================\n";
        cout << "Petugas : " << activeUser.namaLengkap << " (" << activeUser.role << ")\n";
        cout << "Database: MySQL Laragon (simrs) - Terhubung\n";
        cout << "--------------------------------------------------\n";
        cout << "1. [Create] Tambah Akun Petugas / Admin Baru\n";
        cout << "2. [Read]   Lihat Daftar Seluruh Akun Petugas\n";
        cout << "3. [Update] Ubah Data / Reset Password Petugas\n";
        cout << "4. [Delete] Hapus Akun Petugas\n";
        cout << "0. Logout\n";
        cout << "--------------------------------------------------\n";
        pilihan = inputAngka("Pilih menu: ");

        switch (pilihan) {
        case 1: tambahAkunPetugas(conn); break;
        case 2: lihatDaftarPetugas(conn); break;
        case 3: updateAkunPetugas(conn); break;
        case 4: hapusAkunPetugas(conn, activeUser); break;
        case 0: cout << "\nLogging out...\n"; break;
        default:
            cout << "\n[!] Pilihan tidak valid!\n";
            system("pause");
        }
    } while (pilihan != 0);
}