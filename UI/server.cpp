// ============================================================
//  LOST & FOUND - HTTP SERVER
//  Menggunakan httplib.h yang disediakan.
//  File HTML/CSS/JS asli tidak perlu diedit.
//  Server menyajikan script.js yang diberi penghubung API
//  ketika dibuka melalui http://localhost:8080.
// ============================================================

#include "httplib.h"
#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <fstream>
#include <sstream>
#include <cctype>
#include <ctime>
#include <mutex>
#include <algorithm>

using namespace std;

// ------------------------------------------------------------
// Data laporan mengikuti struct dari main.cpp asli.
// ------------------------------------------------------------
struct Laporan {
    int id;
    int jenis;       // 1 = hilang, 2 = temuan
    int kategori;
    int status;      // 1 = belum ditangani, 3 = selesai
    string kontak;
    string namaBarang;
    string lokasi;
    string tanggal;
    string deskripsi;
    string namaPelapor;
};

struct Riwayat {
    string t;
    string d;
};

const int MAKS_LAPORAN = 100;
const string FILE_LAPORAN = "data_laporan.csv";
const string FILE_RIWAYAT = "data_riwayat.csv";

Laporan lapor[MAKS_LAPORAN];
int jumlahLaporan = 0;
int nomorID = 1;
map<int, vector<Riwayat>> histori;
mutex dataMutex;

// ------------------------------------------------------------
// Helper umum
// ------------------------------------------------------------
string tanggalHariIni() {
    time_t now = time(nullptr);
    tm waktu{};
#ifdef _WIN32
    localtime_s(&waktu, &now);
#else
    localtime_r(&now, &waktu);
#endif
    char buffer[11];
    strftime(buffer, sizeof(buffer), "%Y-%m-%d", &waktu);
    return buffer;
}

string jsonEscape(const string& s) {
    string out;
    for (unsigned char c : s) {
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (c < 0x20) {
                    const char* hex = "0123456789abcdef";
                    out += "\\u00";
                    out += hex[(c >> 4) & 0x0f];
                    out += hex[c & 0x0f];
                } else {
                    out += static_cast<char>(c);
                }
        }
    }
    return out;
}

bool jsonGetString(const string& body, const string& key, string& out) {
    const string pola = "\"" + key + "\"";
    size_t p = body.find(pola);
    if (p == string::npos) return false;
    p = body.find(':', p + pola.size());
    if (p == string::npos) return false;
    ++p;
    while (p < body.size() && isspace(static_cast<unsigned char>(body[p]))) ++p;
    if (p >= body.size() || body[p] != '"') return false;
    ++p;

    string hasil;
    bool escape = false;
    for (; p < body.size(); ++p) {
        char c = body[p];
        if (escape) {
            switch (c) {
                case 'n': hasil += '\n'; break;
                case 'r': hasil += '\r'; break;
                case 't': hasil += '\t'; break;
                case 'b': hasil += '\b'; break;
                case 'f': hasil += '\f'; break;
                default: hasil += c; break;
            }
            escape = false;
        } else if (c == '\\') {
            escape = true;
        } else if (c == '"') {
            out = hasil;
            return true;
        } else {
            hasil += c;
        }
    }
    return false;
}

bool jsonGetInt(const string& body, const string& key, int& out) {
    const string pola = "\"" + key + "\"";
    size_t p = body.find(pola);
    if (p == string::npos) return false;
    p = body.find(':', p + pola.size());
    if (p == string::npos) return false;
    ++p;
    while (p < body.size() && isspace(static_cast<unsigned char>(body[p]))) ++p;

    size_t awal = p;
    if (p < body.size() && (body[p] == '-' || body[p] == '+')) ++p;
    while (p < body.size() && isdigit(static_cast<unsigned char>(body[p]))) ++p;
    if (p == awal) return false;
    try {
        out = stoi(body.substr(awal, p - awal));
        return true;
    } catch (...) {
        return false;
    }
}

struct JsonBuilder {
    string s = "{";
    bool pertama = true;

    void pemisah() {
        if (!pertama) s += ',';
        pertama = false;
    }
    JsonBuilder& addStr(const string& k, const string& v) {
        pemisah();
        s += "\"" + k + "\":\"" + jsonEscape(v) + "\"";
        return *this;
    }
    JsonBuilder& addInt(const string& k, long long v) {
        pemisah();
        s += "\"" + k + "\":" + to_string(v);
        return *this;
    }
    JsonBuilder& addBool(const string& k, bool v) {
        pemisah();
        s += "\"" + k + "\":" + string(v ? "true" : "false");
        return *this;
    }
    JsonBuilder& addRaw(const string& k, const string& v) {
        pemisah();
        s += "\"" + k + "\":" + v;
        return *this;
    }
    string build() { return s + "}"; }
};

void kirimJson(httplib::Response& res, int status, const string& isi) {
    res.status = status;
    res.set_content(isi, "application/json; charset=utf-8");
}

void kirimError(httplib::Response& res, int status, const string& pesan) {
    JsonBuilder j;
    j.addBool("ok", false).addStr("pesan", pesan);
    kirimJson(res, status, j.build());
}

// ------------------------------------------------------------
// Mapping jenis, kategori, dan status untuk UI asli.
// Kategori UI: Tas & Dompet, Kunci, Elektronik,
// Dokumen & Kartu, Pakaian & Aksesoris, Lainnya.
// ------------------------------------------------------------
string kategoriKeNama(int kategori) {
    switch (kategori) {
        case 7: return "Tas & Dompet";
        case 5: return "Kunci";
        case 1: return "Elektronik";
        case 2: return "Dokumen & Kartu";
        case 3:
        case 4: return "Pakaian & Aksesoris";
        case 6: return "Lainnya";
        default: return "Lainnya";
    }
}

int kategoriDariNama(const string& kategori) {
    if (kategori == "Tas & Dompet") return 7;
    if (kategori == "Kunci") return 5;
    if (kategori == "Elektronik") return 1;
    if (kategori == "Dokumen & Kartu") return 2;
    if (kategori == "Pakaian & Aksesoris") return 4;
    if (kategori == "Lainnya") return 6;
    return 0;
}

string jenisKeNama(int jenis) {
    return jenis == 1 ? "hilang" : "temuan";
}

int jenisDariNama(const string& jenis) {
    if (jenis == "hilang") return 1;
    if (jenis == "temuan") return 2;
    return 0;
}

// UI: 0 = Belum Ditangani, 1 = Selesai.
// Model C++: 1 = belum ditangani, 3 = selesai/dikembalikan/diambil.
int statusKeUI(int status) {
    return status == 1 ? 0 : 1;
}

int statusDariUI(int status) {
    return status == 0 ? 1 : 3;
}

int cariID(int id) {
    for (int i = 0; i < jumlahLaporan; ++i) {
        if (lapor[i].id == id) return i;
    }
    return -1;
}

bool laporanValid(const string& name, const string& cat, const string& type,
                  const string& loc, const string& date, const string& desc,
                  const string& by, const string& contact) {
    return !name.empty() && kategoriDariNama(cat) != 0 && jenisDariNama(type) != 0 &&
           !loc.empty() && !date.empty() && !desc.empty() && !by.empty() && !contact.empty();
}

// ------------------------------------------------------------
// CSV sederhana dengan dukungan koma dan tanda kutip.
// ------------------------------------------------------------
string csvEscape(const string& s) {
    bool perluKutip = s.find(',') != string::npos ||
                      s.find('"') != string::npos ||
                      s.find('\n') != string::npos ||
                      s.find('\r') != string::npos;
    if (!perluKutip) return s;
    string out = "\"";
    for (char c : s) {
        if (c == '"') out += "\"\"";
        else out += c;
    }
    return out + "\"";
}

vector<string> pisahCsv(const string& baris) {
    vector<string> hasil;
    string field;
    bool dalamKutip = false;
    for (size_t i = 0; i < baris.size(); ++i) {
        char c = baris[i];
        if (dalamKutip) {
            if (c == '"') {
                if (i + 1 < baris.size() && baris[i + 1] == '"') {
                    field += '"';
                    ++i;
                } else {
                    dalamKutip = false;
                }
            } else {
                field += c;
            }
        } else if (c == '"') {
            dalamKutip = true;
        } else if (c == ',') {
            hasil.push_back(field);
            field.clear();
        } else {
            field += c;
        }
    }
    hasil.push_back(field);
    return hasil;
}

void simpanData() {
    ofstream f(FILE_LAPORAN, ios::trunc);
    f << "id,jenis,kategori,status,kontak,namaBarang,lokasi,tanggal,deskripsi,namaPelapor\n";
    for (int i = 0; i < jumlahLaporan; ++i) {
        const Laporan& d = lapor[i];
        f << d.id << ',' << d.jenis << ',' << d.kategori << ',' << d.status << ','
          << csvEscape(d.kontak) << ',' << csvEscape(d.namaBarang) << ','
          << csvEscape(d.lokasi) << ',' << csvEscape(d.tanggal) << ','
          << csvEscape(d.deskripsi) << ',' << csvEscape(d.namaPelapor) << '\n';
    }

    ofstream h(FILE_RIWAYAT, ios::trunc);
    h << "id,riwayat,tanggal\n";
    for (const auto& pasangan : histori) {
        for (const auto& r : pasangan.second) {
            h << pasangan.first << ',' << csvEscape(r.t) << ',' << csvEscape(r.d) << '\n';
        }
    }
}

void muatData() {
    jumlahLaporan = 0;
    nomorID = 1;
    histori.clear();

    ifstream f(FILE_LAPORAN);
    string baris;
    bool header = false;
    while (jumlahLaporan < MAKS_LAPORAN && getline(f, baris)) {
        if (!header) { header = true; continue; }
        if (baris.empty()) continue;
        vector<string> c = pisahCsv(baris);
        if (c.size() < 10) continue;
        try {
            Laporan d{};
            d.id = stoi(c[0]);
            d.jenis = stoi(c[1]);
            d.kategori = stoi(c[2]);
            d.status = stoi(c[3]);
            d.kontak = c[4];
            d.namaBarang = c[5];
            d.lokasi = c[6];
            d.tanggal = c[7];
            d.deskripsi = c[8];
            d.namaPelapor = c[9];
            lapor[jumlahLaporan++] = d;
            nomorID = max(nomorID, d.id + 1);
        } catch (...) {
            // Baris yang tidak valid dilewati.
        }
    }

    ifstream h(FILE_RIWAYAT);
    header = false;
    while (getline(h, baris)) {
        if (!header) { header = true; continue; }
        if (baris.empty()) continue;
        vector<string> c = pisahCsv(baris);
        if (c.size() < 3) continue;
        try {
            int id = stoi(c[0]);
            if (cariID(id) != -1) histori[id].push_back({c[1], c[2]});
        } catch (...) {
            // Baris riwayat yang tidak valid dilewati.
        }
    }

    for (int i = 0; i < jumlahLaporan; ++i) {
        int id = lapor[i].id;
        if (histori[id].empty()) histori[id].push_back({"Laporan dibuat", lapor[i].tanggal});
    }
}

// ------------------------------------------------------------
// Serialisasi JSON yang dipakai JavaScript antarmuka.
// ------------------------------------------------------------
string riwayatKeJson(int id) {
    string hasil = "[";
    auto it = histori.find(id);
    if (it != histori.end()) {
        for (size_t i = 0; i < it->second.size(); ++i) {
            if (i) hasil += ',';
            JsonBuilder j;
            j.addStr("t", it->second[i].t).addStr("d", it->second[i].d);
            hasil += j.build();
        }
    }
    return hasil + "]";
}

string laporanKeJson(const Laporan& d) {
    JsonBuilder j;
    j.addInt("id", d.id)
     .addStr("name", d.namaBarang)
     .addStr("cat", kategoriKeNama(d.kategori))
     .addStr("type", jenisKeNama(d.jenis))
     .addStr("loc", d.lokasi)
     .addStr("date", d.tanggal)
     .addInt("status", statusKeUI(d.status))
     .addStr("by", d.namaPelapor)
     .addStr("contact", d.kontak)
     .addStr("desc", d.deskripsi)
     .addRaw("hist", riwayatKeJson(d.id));
    return j.build();
}

string daftarKeJson() {
    string hasil = "[";
    for (int i = 0; i < jumlahLaporan; ++i) {
        if (i) hasil += ',';
        hasil += laporanKeJson(lapor[i]);
    }
    return hasil + "]";
}

string bacaFile(const string& nama) {
    ifstream f(nama, ios::binary);
    if (!f) return "";
    ostringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

string filePertamaAda(const string& a, const string& b) {
    string isi = bacaFile(a);
    return isi.empty() ? bacaFile(b) : isi;
}

bool gantiSatu(string& teks, const string& dari, const string& ke) {
    size_t p = teks.find(dari);
    if (p == string::npos) return false;
    if (teks.find(dari, p + dari.size()) != string::npos) return false;
    teks.replace(p, dari.size(), ke);
    return true;
}

// Ubah JavaScript hanya pada respons HTTP; file script asli di disk tetap utuh.
bool sambungkanScript(string& js) {
    const string awal = R"JS(route();)JS";
    const string awalBaru = R"JS(fetch('/api/laporan').then(function(r){if(!r.ok)throw Error('Gagal memuat laporan');return r.json();}).then(function(j){D=j.data||[];route();}).catch(function(e){console.error(e);route();toast('Server API tidak dapat dihubungi');});)JS";

    const string hapusLama = R"JS(D.splice(D.indexOf(d),1);m.remove();toast("Laporan dihapus");location.hash="semua")JS";
    const string hapusBaru = R"JS(fetch('/api/laporan/'+d.id,{method:'DELETE'}).then(function(r){return r.json().then(function(j){if(!r.ok)throw Error(j.pesan||'Gagal menghapus laporan');return j;});}).then(function(){D.splice(D.indexOf(d),1);m.remove();toast('Laporan dihapus');location.hash='semua';}).catch(function(e){toast(e.message);});)JS";

    const string statusLama = R"JS(d.status=n;d.hist.push({t:"Status diubah menjadi "+ST[n],d:new Date().toISOString().slice(0,10)});toast("Status disimpan");pageDetail(id);)JS";
    const string statusBaru = R"JS(fetch('/api/laporan/'+id+'/status',{method:'PATCH',headers:{'Content-Type':'application/json'},body:JSON.stringify({status:n})}).then(function(r){return r.json().then(function(j){if(!r.ok)throw Error(j.pesan||'Gagal mengubah status');return j;});}).then(function(j){var ix=D.findIndex(function(x){return x.id==id;});if(ix>=0)D[ix]=j.data;toast('Status disimpan');pageDetail(id);}).catch(function(e){toast(e.message);});)JS";

    const string formLama = R"JS(if(d){d.name=v.name;d.cat=v.cat;d.date=v.date;d.desc=v.desc;d.loc=v.loc;d.by=v.by;d.contact=v.contact;d.type=formType;d.hist.push({t:"Laporan diperbarui",d:new Date().toISOString().slice(0,10)});toast("Perubahan disimpan");location.hash="detail-"+d.id}
  else{var n=Math.max.apply(null,D.map(function(x){return x.id}).concat([0]))+1;D.push({id:n,name:v.name,cat:v.cat,type:formType,loc:v.loc,date:v.date,status:0,by:v.by,contact:v.contact,desc:v.desc,hist:[{t:"Laporan dibuat",d:v.date}]});toast("Laporan terkirim");location.hash="detail-"+n})JS";

    const string formBaru = R"JS(var payload={name:v.name,cat:v.cat,date:v.date,desc:v.desc,loc:v.loc,by:v.by,contact:v.contact,type:formType};var url=d?('/api/laporan/'+d.id):'/api/laporan';fetch(url,{method:d?'PUT':'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(payload)}).then(function(r){return r.json().then(function(j){if(!r.ok)throw Error(j.pesan||'Gagal menyimpan laporan');return j;});}).then(function(j){if(d){var ix=D.findIndex(function(x){return x.id==d.id;});if(ix>=0)D[ix]=j.data;}else{D.push(j.data);}toast(d?'Perubahan disimpan':'Laporan terkirim');location.hash='detail-'+j.data.id;}).catch(function(e){toast(e.message);});)JS";

    return gantiSatu(js, awal, awalBaru) &&
           gantiSatu(js, hapusLama, hapusBaru) &&
           gantiSatu(js, statusLama, statusBaru) &&
           gantiSatu(js, formLama, formBaru);
}

// ------------------------------------------------------------
// Main server dan endpoint REST.
// ------------------------------------------------------------
int main() {
    muatData();

    httplib::Server svr;
    svr.set_default_headers({
        {"Access-Control-Allow-Origin", "*"},
        {"Access-Control-Allow-Methods", "GET, POST, PUT, PATCH, DELETE, OPTIONS"},
        {"Access-Control-Allow-Headers", "Content-Type"}
    });
    svr.Options(R"(.*)", [](const httplib::Request&, httplib::Response& res) {
        res.status = 204;
    });

    // Sajikan halaman utama dan aset sesuai nama pada file HTML.
    auto kirimFile = [](httplib::Response& res, const string& isi, const string& tipe) {
        if (isi.empty()) {
            res.status = 404;
            res.set_content("File tidak ditemukan. Pastikan index.html, style(1).css, dan script(1).js satu folder dengan server.cpp.", "text/plain; charset=utf-8");
            return;
        }
        res.set_content(isi, tipe);
    };

    svr.Get("/", [&](const httplib::Request&, httplib::Response& res) {
        kirimFile(res, bacaFile("index.html"), "text/html; charset=utf-8");
    });
    svr.Get("/index.html", [&](const httplib::Request&, httplib::Response& res) {
        kirimFile(res, bacaFile("index.html"), "text/html; charset=utf-8");
    });
    svr.Get("/style.css", [&](const httplib::Request&, httplib::Response& res) {
        kirimFile(res, filePertamaAda("style.css", "style(1).css"), "text/css; charset=utf-8");
    });
    svr.Get("/script.js", [&](const httplib::Request&, httplib::Response& res) {
        string js = filePertamaAda("script.js", "script(1).js");
        if (js.empty()) {
            kirimFile(res, js, "application/javascript; charset=utf-8");
            return;
        }
        if (!sambungkanScript(js)) {
            res.status = 500;
            res.set_content("Script yang ditemukan tidak sama dengan versi asli yang diberikan. Pastikan memakai script(1).js asli.", "text/plain; charset=utf-8");
            return;
        }
        res.set_content(js, "application/javascript; charset=utf-8");
    });

    // GET /api/status
    svr.Get("/api/status", [](const httplib::Request&, httplib::Response& res) {
        lock_guard<mutex> lock(dataMutex);
        int hilang = 0, temuan = 0, selesai = 0;
        for (int i = 0; i < jumlahLaporan; ++i) {
            if (lapor[i].jenis == 1) ++hilang;
            else ++temuan;
            if (statusKeUI(lapor[i].status) == 1) ++selesai;
        }
        JsonBuilder j;
        j.addBool("ok", true)
         .addInt("total", jumlahLaporan)
         .addInt("hilang", hilang)
         .addInt("temuan", temuan)
         .addInt("selesai", selesai);
        kirimJson(res, 200, j.build());
    });

    // GET /api/laporan
    svr.Get("/api/laporan", [](const httplib::Request&, httplib::Response& res) {
        lock_guard<mutex> lock(dataMutex);
        JsonBuilder j;
        j.addBool("ok", true).addRaw("data", daftarKeJson());
        kirimJson(res, 200, j.build());
    });

    // POST /api/laporan
    svr.Post("/api/laporan", [](const httplib::Request& req, httplib::Response& res) {
        lock_guard<mutex> lock(dataMutex);
        string name, cat, type, loc, date, desc, by, contact;
        jsonGetString(req.body, "name", name);
        jsonGetString(req.body, "cat", cat);
        jsonGetString(req.body, "type", type);
        jsonGetString(req.body, "loc", loc);
        jsonGetString(req.body, "date", date);
        jsonGetString(req.body, "desc", desc);
        jsonGetString(req.body, "by", by);
        jsonGetString(req.body, "contact", contact);

        if (!laporanValid(name, cat, type, loc, date, desc, by, contact)) {
            return kirimError(res, 400, "Data laporan belum lengkap atau kategori/jenis tidak valid.");
        }
        if (jumlahLaporan >= MAKS_LAPORAN) {
            return kirimError(res, 409, "Kapasitas laporan sudah penuh (maksimal 100).");
        }

        Laporan d{};
        d.id = nomorID++;
        d.jenis = jenisDariNama(type);
        d.kategori = kategoriDariNama(cat);
        d.status = 1;
        d.kontak = contact;
        d.namaBarang = name;
        d.lokasi = loc;
        d.tanggal = date;
        d.deskripsi = desc;
        d.namaPelapor = by;
        lapor[jumlahLaporan++] = d;
        histori[d.id].push_back({"Laporan dibuat", date});
        simpanData();

        JsonBuilder j;
        j.addBool("ok", true).addStr("pesan", "Laporan berhasil ditambahkan.").addRaw("data", laporanKeJson(d));
        kirimJson(res, 201, j.build());
    });

    // GET /api/laporan/{id}
    svr.Get(R"(/api/laporan/([0-9]+))", [](const httplib::Request& req, httplib::Response& res) {
        lock_guard<mutex> lock(dataMutex);
        int id = stoi(req.matches[1]);
        int ix = cariID(id);
        if (ix < 0) return kirimError(res, 404, "Laporan tidak ditemukan.");
        JsonBuilder j;
        j.addBool("ok", true).addRaw("data", laporanKeJson(lapor[ix]));
        kirimJson(res, 200, j.build());
    });

    // PUT /api/laporan/{id}
    svr.Put(R"(/api/laporan/([0-9]+))", [](const httplib::Request& req, httplib::Response& res) {
        lock_guard<mutex> lock(dataMutex);
        int id = stoi(req.matches[1]);
        int ix = cariID(id);
        if (ix < 0) return kirimError(res, 404, "Laporan tidak ditemukan.");

        string name, cat, type, loc, date, desc, by, contact;
        jsonGetString(req.body, "name", name);
        jsonGetString(req.body, "cat", cat);
        jsonGetString(req.body, "type", type);
        jsonGetString(req.body, "loc", loc);
        jsonGetString(req.body, "date", date);
        jsonGetString(req.body, "desc", desc);
        jsonGetString(req.body, "by", by);
        jsonGetString(req.body, "contact", contact);
        if (!laporanValid(name, cat, type, loc, date, desc, by, contact)) {
            return kirimError(res, 400, "Data laporan belum lengkap atau kategori/jenis tidak valid.");
        }

        Laporan& d = lapor[ix];
        d.namaBarang = name;
        d.kategori = kategoriDariNama(cat);
        d.jenis = jenisDariNama(type);
        d.lokasi = loc;
        d.tanggal = date;
        d.deskripsi = desc;
        d.namaPelapor = by;
        d.kontak = contact;
        histori[id].push_back({"Laporan diperbarui", tanggalHariIni()});
        simpanData();

        JsonBuilder j;
        j.addBool("ok", true).addStr("pesan", "Laporan berhasil diperbarui.").addRaw("data", laporanKeJson(d));
        kirimJson(res, 200, j.build());
    });

    // PATCH /api/laporan/{id}/status
    svr.Patch(R"(/api/laporan/([0-9]+)/status)", [](const httplib::Request& req, httplib::Response& res) {
        lock_guard<mutex> lock(dataMutex);
        int id = stoi(req.matches[1]);
        int ix = cariID(id);
        if (ix < 0) return kirimError(res, 404, "Laporan tidak ditemukan.");

        int statusUI = -1;
        if (!jsonGetInt(req.body, "status", statusUI) || (statusUI != 0 && statusUI != 1)) {
            return kirimError(res, 400, "Status harus 0 (Belum Ditangani) atau 1 (Selesai).");
        }
        lapor[ix].status = statusDariUI(statusUI);
        histori[id].push_back({string("Status diubah menjadi ") + (statusUI == 1 ? "Selesai" : "Belum Ditangani"), tanggalHariIni()});
        simpanData();

        JsonBuilder j;
        j.addBool("ok", true).addStr("pesan", "Status laporan berhasil diperbarui.").addRaw("data", laporanKeJson(lapor[ix]));
        kirimJson(res, 200, j.build());
    });

    // DELETE /api/laporan/{id}
    svr.Delete(R"(/api/laporan/([0-9]+))", [](const httplib::Request& req, httplib::Response& res) {
        lock_guard<mutex> lock(dataMutex);
        int id = stoi(req.matches[1]);
        int ix = cariID(id);
        if (ix < 0) return kirimError(res, 404, "Laporan tidak ditemukan.");

        for (int i = ix; i < jumlahLaporan - 1; ++i) lapor[i] = lapor[i + 1];
        --jumlahLaporan;
        histori.erase(id);
        simpanData();

        JsonBuilder j;
        j.addBool("ok", true).addStr("pesan", "Laporan berhasil dihapus.");
        kirimJson(res, 200, j.build());
    });

    const int port = 8080;
    cout << "========================================\n";
    cout << "       LOST & FOUND - HTTP SERVER\n";
    cout << "========================================\n";
    cout << "Alamat aplikasi : http://localhost:" << port << '\n';
    cout << "Data laporan    : " << FILE_LAPORAN << '\n';
    cout << "Riwayat laporan : " << FILE_RIWAYAT << '\n';
    cout << "Tekan Ctrl+C untuk menghentikan server.\n";

    if (!svr.listen("0.0.0.0", port)) {
        cerr << "Server gagal berjalan. Port " << port << " mungkin sedang digunakan.\n";
        return 1;
    }
    return 0;
}
