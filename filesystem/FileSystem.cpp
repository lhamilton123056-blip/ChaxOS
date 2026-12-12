#include "FileSystem.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include "MiniJson.h"

namespace fs = std::filesystem;

namespace {
std::string trim(const std::string& s) {
    std::size_t a = 0, b = s.size();
    while (a < b && std::isspace(static_cast<unsigned char>(s[a]))) ++a;
    while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1]))) --b;
    return s.substr(a, b - a);
}

std::string lower(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

std::vector<std::string> splitCsv(const std::string& line) {
    std::vector<std::string> out;
    std::string cell;
    std::stringstream ss(line);
    while (std::getline(ss, cell, ',')) out.push_back(trim(cell));
    if (!line.empty() && line.back() == ',') out.push_back("");
    return out;
}

bool toInt(const std::string& s, int& out) {
    if (s.empty()) return false;
    std::size_t i = (s[0] == '-' || s[0] == '+') ? 1 : 0;
    if (i == s.size()) return false;
    for (std::size_t k = i; k < s.size(); ++k)
        if (!std::isdigit(static_cast<unsigned char>(s[k]))) return false;
    try { out = std::stoi(s); } catch (...) { return false; }
    return true;
}

// "chrome.app" -> "chrome" (nombre del inodo: chrome_Inodo.json)
std::string stemOf(const std::string& name) {
    std::size_t dot = name.rfind('.');
    return (dot == std::string::npos || dot == 0) ? name : name.substr(0, dot);
}

std::string defaultClock() {
    std::time_t t = std::time(nullptr);
    char buf[32];
    std::tm tmv{};
#ifdef _WIN32
    localtime_s(&tmv, &t);
#else
    localtime_r(&t, &tmv);
#endif
    std::strftime(buf, sizeof buf, "%Y-%m-%d %H:%M:%S", &tmv);
    return buf;
}
}  // namespace

FileSystem::FileSystem(const FsConfig& config) : cfg_(config), nextInode_(config.firstInode) {
    if (cfg_.blockMB < 1) cfg_.blockMB = 1;
    if (cfg_.diskMB < cfg_.blockMB) cfg_.diskMB = cfg_.blockMB;
    owner_.assign(static_cast<std::size_t>(cfg_.diskMB / cfg_.blockMB), 0);
    std::error_code ec;
    fs::create_directories(cfg_.storageDir, ec);
    fs::create_directories(cfg_.executionDir, ec);
}

void FileSystem::say(const std::string& text) {
    if (cfg_.log) *cfg_.log << "[FS] " << text << "\n";
}

void FileSystem::reject(int line, const std::string& why) {
    std::string msg = "CSV linea " + std::to_string(line) + ": " + why;
    errors_.push_back(msg);
    say("rechazado - " + msg);
}

std::string FileSystem::now() const { return cfg_.clock ? cfg_.clock() : defaultClock(); }

int FileSystem::freeBlocks() const { return static_cast<int>(std::count(owner_.begin(), owner_.end(), 0)); }

const Inode* FileSystem::find(const std::string& name) const {
    for (const Inode& a : apps_) if (a.name == name) return &a;
    return nullptr;
}

bool FileSystem::allocate(Inode& in, int blocksNeeded) {
    if (blocksNeeded > freeBlocks()) return false;
    in.blocks.clear();
    for (std::size_t b = 0; b < owner_.size() && static_cast<int>(in.blocks.size()) < blocksNeeded; ++b)
        if (owner_[b] == 0) { owner_[b] = in.inode; in.blocks.push_back(static_cast<int>(b)); }
    return true;
}

bool FileSystem::writeInode(const Inode& in) {
    JsonWriter w;
    w.add("name", in.name).add("path", in.path)
     .add("requiredMemoryMB", in.requiredMemoryMB).add("requiredDiskMB", in.requiredDiskMB)
     .add("priority", in.priority).add("ticksRequired", in.ticksRequired)
     .add("permissions", in.permissions).add("inode", in.inode).add("blocks", in.blocks)
     .add("creationDate", in.creationDate).add("lastAccessDate", in.lastAccessDate);
    return writeTextFile(in.inodeFile, w.str());
}

// Pasos 1-2
bool FileSystem::installFromCsv() {
    std::ifstream in(cfg_.csvPath);
    if (!in) {
        errors_.push_back("no se pudo abrir el CSV: " + cfg_.csvPath);
        say(errors_.back());
        return false;
    }
    std::string line;
    if (!std::getline(in, line)) {
        errors_.push_back("el CSV esta vacio: " + cfg_.csvPath);
        say(errors_.back());
        return false;
    }
    if (line.size() >= 3 && static_cast<unsigned char>(line[0]) == 0xEF) line = line.substr(3);  // BOM

    // Las columnas se buscan por nombre del encabezado, no por posicion.
    std::vector<std::string> header = splitCsv(line);
    auto col = [&](const char* name) {
        for (std::size_t i = 0; i < header.size(); ++i) if (lower(header[i]) == lower(name)) return static_cast<int>(i);
        return -1;
    };
    const int cName = col("ProcessName"), cPrio = col("Priority"), cMem = col("RequiredMemoryMB"),
              cDisk = col("RequiredDiskMB"), cTicks = col("TicksRequired"), cPath = col("InstallPath"),
              cTick = col("CreateTick");
    if (cName < 0 || cPrio < 0 || cMem < 0 || cDisk < 0 || cTicks < 0 || cPath < 0 || cTick < 0) {
        errors_.push_back("el CSV no tiene todas las columnas: ProcessName, Priority, RequiredMemoryMB, "
                          "RequiredDiskMB, TicksRequired, InstallPath, CreateTick");
        say(errors_.back());
        return false;
    }
    const int need = std::max({cName, cPrio, cMem, cDisk, cTicks, cPath, cTick});

    int lineNo = 1;
    while (std::getline(in, line)) {
        ++lineNo;
        if (trim(line).empty()) continue;
        std::vector<std::string> f = splitCsv(line);
        if (static_cast<int>(f.size()) <= need) { reject(lineNo, "faltan columnas"); continue; }

        Inode a;
        a.name = f[cName];
        a.path = f[cPath];
        if (a.name.empty() || a.name == "." || a.name == ".." ||
            a.name.find_first_of("/\\:*?\"<>|") != std::string::npos) {
            reject(lineNo, "nombre de proceso invalido \"" + a.name + "\""); continue;
        }
        if (!toInt(f[cPrio], a.priority) || !toInt(f[cMem], a.requiredMemoryMB) ||
            !toInt(f[cDisk], a.requiredDiskMB) || !toInt(f[cTicks], a.ticksRequired) ||
            !toInt(f[cTick], a.createTick)) {
            reject(lineNo, "\"" + a.name + "\": hay un valor numerico invalido"); continue;
        }
        if (a.ticksRequired <= 0)    { reject(lineNo, "\"" + a.name + "\": TicksRequired debe ser > 0"); continue; }
        if (a.requiredMemoryMB < 0)  { reject(lineNo, "\"" + a.name + "\": RequiredMemoryMB no puede ser negativo"); continue; }
        if (a.requiredDiskMB <= 0)   { reject(lineNo, "\"" + a.name + "\": RequiredDiskMB debe ser > 0"); continue; }
        if (a.createTick < 0)        { reject(lineNo, "\"" + a.name + "\": CreateTick no puede ser negativo"); continue; }

        // InstallPath normalizado: empieza con "/" y no termina con "/"; sin ".." ni "\"
        std::string folder = a.path;
        if (folder.find("..") != std::string::npos || folder.find('\\') != std::string::npos) {
            reject(lineNo, "\"" + a.name + "\": InstallPath invalido \"" + folder + "\""); continue;
        }
        if (folder.empty() || folder[0] != '/') folder = "/" + folder;
        while (folder.size() > 1 && folder.back() == '/') folder.pop_back();
        a.path = (folder == "/" ? "" : folder) + "/" + a.name;

        if (std::any_of(apps_.begin(), apps_.end(), [&](const Inode& o) { return o.path == a.path; })) {
            reject(lineNo, "\"" + a.path + "\" ya esta instalado"); continue;
        }

        a.inode = nextInode_;
        const int blocksNeeded = (a.requiredDiskMB + cfg_.blockMB - 1) / cfg_.blockMB;
        if (!allocate(a, blocksNeeded)) {
            reject(lineNo, "\"" + a.name + "\": disco lleno (necesita " + std::to_string(blocksNeeded) +
                           " bloques y hay " + std::to_string(freeBlocks()) + " libres)");
            continue;
        }
        ++nextInode_;

        // carpetas de la ruta + carpeta propia de la app con su <app>_Inodo.json
        a.folder = (fs::path(cfg_.storageDir) / fs::path(a.path.substr(1))).string();
        std::error_code ec;
        fs::create_directories(a.folder, ec);
        a.inodeFile = (fs::path(a.folder) / (stemOf(a.name) + "_Inodo.json")).string();
        a.creationDate = a.lastAccessDate = now();
        if (ec || !writeInode(a)) {
            for (int b : a.blocks) owner_[static_cast<std::size_t>(b)] = 0;   // deshace la reserva
            reject(lineNo, "\"" + a.name + "\": no se pudo escribir el inodo en " + a.folder);
            continue;
        }
        say("instalado " + a.path + " -> inodo " + std::to_string(a.inode) + ", " +
            std::to_string(a.blocks.size()) + " bloques (" + std::to_string(a.requiredDiskMB) + " MB)");
        apps_.push_back(a);
    }
    return true;
}

// Paso 3
int FileSystem::release(int nowTick) {
    int sent = 0;
    for (Inode& a : apps_) {
        if (a.released || a.createTick > nowTick) continue;
        JsonWriter w;
        w.add("name", a.name).add("requiredMemoryMB", a.requiredMemoryMB).add("priority", a.priority)
         .add("ticksRequired", a.ticksRequired).add("status", "NEW");

        fs::path target = fs::path(cfg_.executionDir) / (a.name + ".json");
        std::error_code ec;
        if (fs::exists(target, ec)) target = fs::path(cfg_.executionDir) / (a.name + "_" + std::to_string(a.inode) + ".json");
        if (!writeTextFile(target.string(), w.str())) {
            say("no se pudo escribir " + target.string() + "; se reintenta en el siguiente tick");
            continue;
        }
        a.released = true;
        a.lastAccessDate = now();
        writeInode(a);                       // el inodo conserva el último acceso
        ++sent;
        say("tick " + std::to_string(nowTick) + ": " + a.name + " enviado a Ejecucion (status NEW)");
    }
    return sent;
}

bool FileSystem::allReleased() const {
    return std::all_of(apps_.begin(), apps_.end(), [](const Inode& a) { return a.released; });
}

bool FileSystem::remove(const std::string& name) {
    auto it = std::find_if(apps_.begin(), apps_.end(), [&](const Inode& a) { return a.name == name; });
    if (it == apps_.end()) return false;
    for (int b : it->blocks) owner_[static_cast<std::size_t>(b)] = 0;
    std::error_code ec;
    fs::remove_all(it->folder, ec);
    say(it->path + " eliminado: " + std::to_string(it->blocks.size()) + " bloques liberados");
    apps_.erase(it);
    return true;
}
