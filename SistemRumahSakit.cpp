#include <iostream>
#include "Models.h"
#include "Database.h"
#include "Auth.h"
#include "Pasien.h"

using namespace std;

// RUTE 1: Pelayanan & CRUD Data Pasien (Untuk Petugas Loket / Perawat / Dokter)
void menuPasien(MYSQL* conn, const User& activeUser) {
    int pilihan;
    do {
        system("cls");
        cout << "==================================================\n";
        cout << "    RUTE 1: PELAYANAN DATA PASIEN (UMUM & BPJS)   \n";
        cout << "==================================================\n";
        cout << "Petugas : " << activeUser.namaLengkap << " (" << activeUser.role << ")\n";
        cout << "Database: MySQL Laragon (simrs) - Terhubung\n";
        cout << "--------------------------------------------------\n";
        cout << "1. [Create] Pendaftaran Pasien Baru (Umum / BPJS)\n";
        cout << "2. [Read]   Lihat & Cari Daftar Pasien\n";
        cout << "3. [Update] Ubah Poli / Status BPJS & Rujukan\n";
        cout << "4. [Delete] Hapus Data Pasien\n";
        cout << "0. Logout\n";
        cout << "--------------------------------------------------\n";
        pilihan = inputAngka("Pilih menu: ");

        switch (pilihan) {
        case 1: tambahPasien(conn, activeUser); break;
        case 2: lihatDaftarPasien(conn); break;
        case 3: updateDataPasien(conn); break;
        case 4: hapusDataPasien(conn); break;
        case 0: cout << "\nLogging out...\n"; break;
        default:
            cout << "\n[!] Pilihan tidak valid!\n";
            system("pause");
        }
    } while (pilihan != 0);
}

int main() {
    MYSQL* conn = connectDatabase();
    if (!conn) {
        system("pause");
        return 1;
    }

    int menuAwal;
    do {
        system("cls");
        cout << "==========================================\n";
        cout << "     PORTAL SIMRS - RUMAH SAKIT UMUM      \n";
        cout << "==========================================\n";
        cout << "1. Login\n";
        cout << "0. Keluar Aplikasi\n";
        cout << "------------------------------------------\n";
        menuAwal = inputAngka("Pilih menu: ");

        if (menuAwal == 1) {
            User activeUser;
            if (loginUser(conn, activeUser)) {
                cout << "\n[+] Login Berhasil! Selamat bertugas, " << activeUser.namaLengkap << ".\n";
                system("pause");

                // Pemisahan Rute Berdasarkan Role
                if (activeUser.role == "Super Admin") {
                    menuKelolaPetugas(conn, activeUser); // Rute 2: CRUD Akun Petugas
                }
                else {
                    menuPasien(conn, activeUser);        // Rute 1: CRUD Data Pasien
                }
            }
            else {
                cout << "\n[!] Username atau Password salah!\n";
                system("pause");
            }
        }
        else if (menuAwal != 0) {
            cout << "\n[!] Pilihan tidak valid!\n";
            system("pause");
        }
    } while (menuAwal != 0);

    mysql_close(conn);
    return 0;
}