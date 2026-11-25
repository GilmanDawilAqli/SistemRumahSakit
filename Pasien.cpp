#include "Pasien.h"
#include "Database.h"
#include <iostream>
#include <iomanip>
#include <sstream>

using namespace std;

string generateNoRM(MYSQL* conn) {
    string query = "SELECT COALESCE(MAX(id), 0) + 1 FROM pasien";
    int nextId = 1;
    if (mysql_query(conn, query.c_str()) == 0) {
        MYSQL_RES* res = mysql_store_result(conn);
        if (res) {
            MYSQL_ROW row = mysql_fetch_row(res);
            if (row && row[0]) {
                nextId = stoi(row[0]);
            }
            mysql_free_result(res);
        }
    }
    ostringstream oss;
    oss << "RM-2026-" << setw(4) << setfill('0') << nextId;
    return oss.str();
}

static string pilihPoliTujuan() {
    cout << "\nPilih Poli Tujuan:\n";
    cout << "1. Poli Umum\n";
    cout << "2. Poli Penyakit Dalam\n";
    cout << "3. Poli Anak\n";
    cout << "4. Poli Gigi & Mulut\n";
    cout << "5. Poli Kandungan (Obgyn)\n";
    cout << "6. Instalasi Gawat Darurat (IGD)\n";
    int pil = inputAngka("Pilihan Poli (1-6): ");
    switch (pil) {
    case 1: return "Poli Umum";
    case 2: return "Poli Penyakit Dalam";
    case 3: return "Poli Anak";
    case 4: return "Poli Gigi & Mulut";
    case 5: return "Poli Kandungan";
    case 6: return "IGD";
    default: return "Poli Umum";
    }
}

void tambahPasien(MYSQL* conn, const User& activeUser) {
    system("cls");
    string noRM = generateNoRM(conn);

    cout << "==================================================\n";
    cout << "        PENDAFTARAN PASIEN BARU (RAWAT JALAN)     \n";
    cout << "==================================================\n";
    cout << "No. Rekam Medis (Otomatis) : " << noRM << "\n";
    cout << "--------------------------------------------------\n";

    string nik, nama, jk, alamat, jenisLayanan, poli, keluhan;
    string noBpjs = "-", kelasBpjs = "-", faskesAsal = "-", noRujukan = "-";

    while (true) {
        cout << "NIK (16 Digit KTP)         : ";
        getline(cin, nik);
        if (nik.length() == 16) break;
        cout << "[!] NIK harus berjumlah 16 digit.\n";
    }

    cout << "Nama Lengkap Pasien        : ";
    getline(cin, nama);

    while (true) {
        cout << "Jenis Kelamin (L/P)        : ";
        getline(cin, jk);
        if (jk == "L" || jk == "l") { jk = "L"; break; }
        if (jk == "P" || jk == "p") { jk = "P"; break; }
        cout << "[!] Masukkan L untuk Laki-laki atau P untuk Perempuan.\n";
    }

    int umur = inputAngka("Umur (Tahun)               : ");

    cout << "Alamat Domisili            : ";
    getline(cin, alamat);

    cout << "\nJenis Kepesertaan / Pembayaran:\n";
    cout << "1. Pasien Umum (Mandiri / Tunai)\n";
    cout << "2. BPJS Kesehatan (JKN-KIS)\n";
    int pilLayanan = inputAngka("Pilihan (1-2): ");

    if (pilLayanan == 2) {
        jenisLayanan = "BPJS";
        cout << "\n--- Kelengkapan Administrasi BPJS Kesehatan ---\n";
        while (true) {
            cout << "Nomor Kartu BPJS (13 Digit): ";
            getline(cin, noBpjs);
            if (noBpjs.length() == 13) break;
            cout << "[!] Nomor kartu BPJS harus 13 digit.\n";
        }

        int pilKelas = inputAngka("Kelas Hak Rawat (1 / 2 / 3): ");
        if (pilKelas == 1) kelasBpjs = "Kelas 1";
        else if (pilKelas == 2) kelasBpjs = "Kelas 2";
        else kelasBpjs = "Kelas 3";

        cout << "Nama Faskes Tingkat 1      : ";
        getline(cin, faskesAsal);

        cout << "No. Rujukan FKTP (isi 'IGD' jika darurat): ";
        getline(cin, noRujukan);
    }
    else {
        jenisLayanan = "Umum";
    }

    poli = pilihPoliTujuan();

    cout << "Keluhan Utama Pasien       : ";
    getline(cin, keluhan);

    string query = "INSERT INTO pasien (no_rm, nik, nama_pasien, jenis_kelamin, umur, alamat, "
        "jenis_layanan, no_bpjs, kelas_bpjs, faskes_asal, no_rujukan, poli_tujuan, keluhan, petugas_pencatat) VALUES ('" +
        escapeString(conn, noRM) + "', '" +
        escapeString(conn, nik) + "', '" +
        escapeString(conn, nama) + "', '" +
        escapeString(conn, jk) + "', " +
        to_string(umur) + ", '" +
        escapeString(conn, alamat) + "', '" +
        escapeString(conn, jenisLayanan) + "', '" +
        escapeString(conn, noBpjs) + "', '" +
        escapeString(conn, kelasBpjs) + "', '" +
        escapeString(conn, faskesAsal) + "', '" +
        escapeString(conn, noRujukan) + "', '" +
        escapeString(conn, poli) + "', '" +
        escapeString(conn, keluhan) + "', '" +
        escapeString(conn, activeUser.namaLengkap) + "')";

    if (mysql_query(conn, query.c_str()) == 0) {
        cout << "\n[+] Data pasien berhasil didaftarkan dengan No. RM: " << noRM << "\n";
        if (jenisLayanan == "BPJS") {
            cout << "[+] SEP (Surat Eligibilitas Peserta) BPJS siap dicetak untuk " << poli << ".\n";
        }
    }
    else {
        cout << "\n[!] Gagal menyimpan data pasien: " << mysql_error(conn) << "\n";
    }
    system("pause");
}

void lihatDaftarPasien(MYSQL* conn) {
    system("cls");
    cout << "==========================================================================================================\n";
    cout << "                                  DAFTAR PASIEN TERDAFTAR - SIMRS                                         \n";
    cout << "==========================================================================================================\n";
    cout << "1. Tampilkan Semua Pasien\n";
    cout << "2. Cari Pasien (Berdasarkan No. RM / NIK / Nama)\n";
    int mode = inputAngka("Pilih opsi (1-2): ");

    string query = "SELECT no_rm, nik, nama_pasien, jenis_kelamin, umur, jenis_layanan, no_bpjs, faskes_asal, no_rujukan, poli_tujuan, keluhan FROM pasien ";
    if (mode == 2) {
        string keyword;
        cout << "Masukkan kata kunci pencarian: ";
        getline(cin, keyword);
        string safeKey = escapeString(conn, keyword);
        query += "WHERE no_rm LIKE '%" + safeKey + "%' OR nik LIKE '%" + safeKey + "%' OR nama_pasien LIKE '%" + safeKey + "%' ";
    }
    query += "ORDER BY id DESC";

    if (mysql_query(conn, query.c_str()) != 0) {
        cout << "[Query Error] " << mysql_error(conn) << "\n";
        system("pause");
        return;
    }

    MYSQL_RES* res = mysql_store_result(conn);
    if (!res || mysql_num_rows(res) == 0) {
        cout << "\n[i] Tidak ada data pasien yang ditemukan.\n";
        if (res) mysql_free_result(res);
        system("pause");
        return;
    }

    cout << "\n" << left
        << setw(14) << "No. RM"
        << setw(18) << "NIK"
        << setw(22) << "Nama Pasien"
        << setw(6) << "L/P"
        << setw(9) << "Layanan"
        << setw(15) << "No. BPJS"
        << setw(20) << "Poli Tujuan" << "\n";
    cout << string(104, '-') << "\n";

    MYSQL_ROW row;
    while ((row = mysql_fetch_row(res))) {
        cout << left
            << setw(14) << (row[0] ? row[0] : "-")
            << setw(18) << (row[1] ? row[1] : "-")
            << setw(22) << (row[2] ? string(row[2]).substr(0, 20) : "-")
            << setw(6) << (row[3] ? row[3] : "-")
            << setw(9) << (row[5] ? row[5] : "-")
            << setw(15) << (row[6] ? row[6] : "-")
            << setw(20) << (row[9] ? row[9] : "-") << "\n";

        if (row[5] && string(row[5]) == "BPJS") {
            cout << "   -> Faskes 1: " << (row[7] ? row[7] : "-")
                << " | No. Rujukan: " << (row[8] ? row[8] : "-")
                << " | Keluhan: " << (row[10] ? row[10] : "-") << "\n";
        }
        else {
            cout << "   -> Pembayaran Mandiri | Keluhan: " << (row[10] ? row[10] : "-") << "\n";
        }
    }

    mysql_free_result(res);
    cout << string(104, '-') << "\n";
    system("pause");
}

void updateDataPasien(MYSQL* conn) {
    system("cls");
    cout << "==================================================\n";
    cout << "         UPDATE DATA / RUJUKAN PASIEN             \n";
    cout << "==================================================\n";

    string targetRM;
    cout << "Masukkan No. Rekam Medis (contoh: RM-2026-0001): ";
    getline(cin, targetRM);

    string cekQuery = "SELECT nama_pasien, jenis_layanan, poli_tujuan FROM pasien WHERE no_rm = '" +
        escapeString(conn, targetRM) + "' LIMIT 1";

    if (mysql_query(conn, cekQuery.c_str()) != 0) {
        cout << "[Query Error] " << mysql_error(conn) << "\n";
        system("pause");
        return;
    }

    MYSQL_RES* res = mysql_store_result(conn);
    if (!res || mysql_num_rows(res) == 0) {
        cout << "\n[!] Pasien dengan No. RM '" << targetRM << "' tidak ditemukan.\n";
        if (res) mysql_free_result(res);
        system("pause");
        return;
    }

    MYSQL_ROW row = mysql_fetch_row(res);
    cout << "\nData Ditemukan:\n";
    cout << "Nama Pasien   : " << row[0] << "\n";
    cout << "Status Awal   : " << row[1] << "\n";
    cout << "Poli Awal     : " << row[2] << "\n";
    mysql_free_result(res);

    cout << "\nPilih Data yang Ingin Diperbarui:\n";
    cout << "1. Pindah Poli Tujuan & Perbarui Keluhan\n";
    cout << "2. Ubah Status Pembayaran (Umum <-> BPJS Kesehatan)\n";
    int pil = inputAngka("Pilihan (1-2): ");

    string updateQuery;
    if (pil == 1) {
        string poliBaru = pilihPoliTujuan();
        string keluhanBaru;
        cout << "Keluhan Terbaru: ";
        getline(cin, keluhanBaru);

        updateQuery = "UPDATE pasien SET poli_tujuan = '" + escapeString(conn, poliBaru) +
            "', keluhan = '" + escapeString(conn, keluhanBaru) +
            "' WHERE no_rm = '" + escapeString(conn, targetRM) + "'";
    }
    else if (pil == 2) {
        cout << "\nUbah Kepesertaan Menjadi:\n";
        cout << "1. Pasien Umum (Mandiri)\n";
        cout << "2. BPJS Kesehatan\n";
        int jenisBaru = inputAngka("Pilihan (1-2): ");

        if (jenisBaru == 2) {
            string noBpjs, kelasBpjs, faskesAsal, noRujukan;
            while (true) {
                cout << "Nomor Kartu BPJS (13 Digit): ";
                getline(cin, noBpjs);
                if (noBpjs.length() == 13) break;
                cout << "[!] Nomor kartu BPJS harus 13 digit.\n";
            }
            int pilKelas = inputAngka("Kelas Hak Rawat (1 / 2 / 3): ");
            kelasBpjs = (pilKelas == 1) ? "Kelas 1" : (pilKelas == 2 ? "Kelas 2" : "Kelas 3");

            cout << "Nama Faskes Tingkat 1      : ";
            getline(cin, faskesAsal);
            cout << "Nomor Rujukan FKTP         : ";
            getline(cin, noRujukan);

            updateQuery = "UPDATE pasien SET jenis_layanan = 'BPJS', no_bpjs = '" + escapeString(conn, noBpjs) +
                "', kelas_bpjs = '" + escapeString(conn, kelasBpjs) +
                "', faskes_asal = '" + escapeString(conn, faskesAsal) +
                "', no_rujukan = '" + escapeString(conn, noRujukan) +
                "' WHERE no_rm = '" + escapeString(conn, targetRM) + "'";
        }
        else {
            updateQuery = "UPDATE pasien SET jenis_layanan = 'Umum', no_bpjs = '-', kelas_bpjs = '-', "
                "faskes_asal = '-', no_rujukan = '-' WHERE no_rm = '" + escapeString(conn, targetRM) + "'";
        }
    }
    else {
        cout << "[!] Pilihan dibatalkan.\n";
        system("pause");
        return;
    }

    if (mysql_query(conn, updateQuery.c_str()) == 0) {
        cout << "\n[+] Data pasien " << targetRM << " berhasil diperbarui!\n";
    }
    else {
        cout << "\n[!] Gagal memperbarui data: " << mysql_error(conn) << "\n";
    }
    system("pause");
}

void hapusDataPasien(MYSQL* conn) {
    system("cls");
    cout << "==================================================\n";
    cout << "              HAPUS DATA PASIEN                   \n";
    cout << "==================================================\n";

    string targetRM;
    cout << "Masukkan No. Rekam Medis yang akan dihapus: ";
    getline(cin, targetRM);

    string cekQuery = "SELECT nama_pasien, jenis_layanan, poli_tujuan FROM pasien WHERE no_rm = '" +
        escapeString(conn, targetRM) + "' LIMIT 1";

    if (mysql_query(conn, cekQuery.c_str()) != 0) {
        cout << "[Query Error] " << mysql_error(conn) << "\n";
        system("pause");
        return;
    }

    MYSQL_RES* res = mysql_store_result(conn);
    if (!res || mysql_num_rows(res) == 0) {
        cout << "\n[!] Data pasien dengan No. RM '" << targetRM << "' tidak ditemukan.\n";
        if (res) mysql_free_result(res);
        system("pause");
        return;
    }

    MYSQL_ROW row = mysql_fetch_row(res);
    cout << "\nDetail Pasien:\n";
    cout << "Nama    : " << row[0] << "\n";
    cout << "Layanan : " << row[1] << "\n";
    cout << "Poli    : " << row[2] << "\n";
    mysql_free_result(res);

    string konfirmasi;
    cout << "\nYakin ingin menghapus permanen data ini? (Y/N): ";
    getline(cin, konfirmasi);

    if (konfirmasi == "Y" || konfirmasi == "y") {
        string delQuery = "DELETE FROM pasien WHERE no_rm = '" + escapeString(conn, targetRM) + "'";
        if (mysql_query(conn, delQuery.c_str()) == 0) {
            cout << "\n[+] Data pasien berhasil dihapus dari database.\n";
        }
        else {
            cout << "\n[!] Gagal menghapus data: " << mysql_error(conn) << "\n";
        }
    }
    else {
        cout << "\n[i] Penghapusan dibatalkan.\n";
    }
    system("pause");
}