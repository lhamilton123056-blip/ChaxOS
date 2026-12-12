// Pruebas del Sistema de Archivos. Ejecutar desde la raíz del repo: make test_filesystem && ./test_filesystem
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include "FileSystem.h"
#include "PcbFiles.h"

namespace fs = std::filesystem;
static int passed = 0, failed = 0;
#define CHECK(desc, cond) do { if (cond) { ++passed; std::cout << "[OK]   " << desc << "\n"; } \
    else { ++failed; std::cout << "[FAIL] " << desc << "\n"; } } while (0)
using V = std::vector<int>;

static const std::string T = "test_tmp";
static const char* kHeader = "ProcessName,Priority,RequiredMemoryMB,RequiredDiskMB,TicksRequired,InstallPath,CreateTick";

static std::string slurp(const std::string& p) { std::string s; readTextFile(p, s); return s; }

struct Env {
    FsConfig cfg;
    std::string csv;
    explicit Env(const std::string& n, const std::string& body, const std::string& header = kHeader,
                 const std::string& eol = "\n") {
        fs::remove_all(T + "/" + n);
        fs::create_directories(T + "/" + n);
        csv = T + "/" + n + "/datos.csv";
        std::ofstream out(csv, std::ios::binary);
        std::string b = body, h = header;
        std::string text = h + eol;
        std::stringstream ss(b); std::string line;
        while (std::getline(ss, line)) text += line + eol;
        out << text;
        cfg.csvPath = csv;
        cfg.storageDir = T + "/" + n + "/Almacenamiento";
        cfg.executionDir = T + "/" + n + "/Ejecucion";
        cfg.clock = [this]() { return now; };
    }
    std::string now = "2026-12-01 08:15:33";
};

static const char* kSample =
    "chrome.app,3,20,150,12,/apps,0\n"
    "firefox.app,2,25,120,10,/apps,3\n"
    "spotify.app,4,10,50,6,/apps,5\n"
    "discord.app,5,15,70,8,/apps,10\n";

int main() {
    std::cout << "== Pasos 1-2: instalar desde el CSV ==\n";
    { Env e("instala", kSample); FileSystem f(e.cfg);
      CHECK("lee el CSV", f.installFromCsv());
      CHECK("instala las 4 apps sin errores", f.apps().size() == 4 && f.errors().empty());
      CHECK("inodos consecutivos desde 101", f.apps()[0].inode == 101 && f.apps()[3].inode == 104);
      CHECK("bloques por app: 150 MB/40 = 4, 120/40 = 3, 50/40 = 2, 70/40 = 2",
            f.apps()[0].blocks.size() == 4 && f.apps()[1].blocks.size() == 3 &&
            f.apps()[2].blocks.size() == 2 && f.apps()[3].blocks.size() == 2);
      CHECK("chrome usa los primeros bloques 0..3 y firefox los siguientes",
            f.apps()[0].blocks == V({0, 1, 2, 3}) && f.apps()[1].blocks == V({4, 5, 6}));
      CHECK("11 bloques ocupados de 25", f.freeBlocks() == 14 && f.totalBlocks() == 25);
      CHECK("crea la carpeta de la ruta y el inodo dentro",
            fs::exists(e.cfg.storageDir + "/apps/chrome.app/chrome_Inodo.json"));
      FlatJson j; std::string err; std::string text = slurp(e.cfg.storageDir + "/apps/chrome.app/chrome_Inodo.json");
      CHECK("el inodo es JSON valido", parseFlatJson(text, j, err));
      std::string s1, s2, s3; int mem = 0, disk = 0, prio = 0, ticks = 0, ino = 0; V blocks;
      j.getString("name", s1); j.getString("path", s2); j.getString("permissions", s3);
      j.getInt("requiredMemoryMB", mem); j.getInt("requiredDiskMB", disk); j.getInt("priority", prio);
      j.getInt("ticksRequired", ticks); j.getInt("inode", ino); j.getArray("blocks", blocks);
      CHECK("campos de la muestra del profe (chrome.app, /apps/chrome.app, 20 MB, 150 MB, prio 3, 12 ticks, rwx)",
            s1 == "chrome.app" && s2 == "/apps/chrome.app" && mem == 20 && disk == 150 && prio == 3 &&
            ticks == 12 && s3 == "rwx" && ino == 101 && blocks == V({0, 1, 2, 3}));
      CHECK("lleva las fechas de creacion y ultimo acceso", j.has("creationDate") && j.has("lastAccessDate"));
      // Mismas claves, en el mismo orden, que el JSON de la muestra (imagen del profe)
      const char* orden[] = {"name","path","requiredMemoryMB","requiredDiskMB","priority","ticksRequired",
                             "permissions","inode","blocks","creationDate","lastAccessDate"};
      std::size_t pos = 0; bool enOrden = true;
      for (const char* k : orden) { std::size_t q = text.find(std::string("\"") + k + "\""); if (q == std::string::npos || q < pos) enOrden = false; else pos = q; }
      CHECK("las claves salen en el orden de la muestra", enOrden);
      FlatJson m; parseFlatJson(slurp("data/muestras_profe/SistemaArchivos.json"), m, err);
      bool todas = true; for (const auto& kv : m.strings) if (!j.strings.count(kv.first)) todas = false;
      for (const auto& kv : m.numbers) if (!j.numbers.count(kv.first)) todas = false;
      for (const auto& kv : m.arrays) if (!j.arrays.count(kv.first)) todas = false;
      CHECK("incluye todas las claves de data/muestras_profe/SistemaArchivos.json", todas);
      CHECK("nada se manda a Ejecucion todavia", !fs::exists(e.cfg.executionDir + "/chrome.app.json")); }

    std::cout << "== Paso 3: mandar a Ejecucion segun CreateTick ==\n";
    { Env e("release", kSample); FileSystem f(e.cfg); f.installFromCsv();
      e.now = "2026-12-01 09:00:00";
      CHECK("en el tick 0 solo sale chrome", f.release(0) == 1 && fs::exists(e.cfg.executionDir + "/chrome.app.json") &&
            !fs::exists(e.cfg.executionDir + "/firefox.app.json"));
      FlatJson j; std::string err; ProcessSpec s;
      parseFlatJson(slurp(e.cfg.executionDir + "/chrome.app.json"), j, err);
      CHECK("es un PCBInput valido que el PCB acepta (status NEW)", parsePcbInput(j, s, err));
      CHECK("con name, memoria, prioridad y ticks del CSV", s.name == "chrome.app" && s.requiredMemoryMB == 20 &&
            s.priority == 3 && s.ticksRequired == 12);
      CHECK("no se vuelve a mandar", f.release(0) == 0);
      CHECK("en el tick 3 sale firefox (y solo el)", f.release(3) == 1 && fs::exists(e.cfg.executionDir + "/firefox.app.json"));
      CHECK("si se salta de golpe al tick 100 salen las que faltan", f.release(100) == 2 && f.allReleased());
      CHECK("el archivo de Almacenamiento permanece", fs::exists(e.cfg.storageDir + "/apps/chrome.app/chrome_Inodo.json"));
      CHECK("el inodo actualiza lastAccessDate pero conserva creationDate",
            slurp(e.cfg.storageDir + "/apps/chrome.app/chrome_Inodo.json").find("\"lastAccessDate\": \"2026-12-01 09:00:00\"") != std::string::npos &&
            slurp(e.cfg.storageDir + "/apps/chrome.app/chrome_Inodo.json").find("\"creationDate\": \"2026-12-01 08:15:33\"") != std::string::npos); }

    std::cout << "== Eliminar ==\n";
    { Env e("remove", kSample); FileSystem f(e.cfg); f.installFromCsv();
      CHECK("remove de una app existente", f.remove("chrome.app"));
      CHECK("libera sus bloques", f.freeBlocks() == 25 - 7);
      CHECK("borra su carpeta de Almacenamiento", !fs::exists(e.cfg.storageDir + "/apps/chrome.app"));
      CHECK("ya no esta en la lista y no se manda", f.find("chrome.app") == nullptr && f.release(0) == 0);
      CHECK("remove de algo que no existe devuelve false", !f.remove("nada.app")); }

    std::cout << "== Filas invalidas: se rechazan sin detener al resto ==\n";
    { Env e("malas",
            "ok.app,1,10,40,5,/apps,0\n"
            "negativo.app,1,10,40,-3,/apps,0\n"
            "letras.app,uno,10,40,5,/apps,0\n"
            "ok.app,1,10,40,5,/apps,0\n"
            "../escape,1,10,40,5,/apps,0\n"
            "sindisco.app,1,10,0,5,/apps,0\n"
            "corta.app,1,10\n"
            "\n"
            "segunda.app,2,10,40,5,apps/,2\n");
      FileSystem f(e.cfg);
      CHECK("el CSV se lee", f.installFromCsv());
      CHECK("solo se instalan las 2 filas buenas", f.apps().size() == 2);
      CHECK("se reportan los 6 rechazos", f.errors().size() == 6);
      CHECK("InstallPath sin '/' inicial y con '/' final se normaliza", f.find("segunda.app") && f.find("segunda.app")->path == "/apps/segunda.app");
      CHECK("nombre con '..' no escapa de Almacenamiento", !fs::exists(T + "/malas/escape")); }

    std::cout << "== Disco lleno ==\n";
    { Env e("lleno", "a.app,1,10,150,5,/apps,0\nb.app,1,10,150,5,/apps,0\nc.app,1,10,40,5,/apps,0\n");
      e.cfg.diskMB = 200; e.cfg.blockMB = 40;                       // 5 bloques
      FileSystem f(e.cfg); f.installFromCsv();
      CHECK("a.app ocupa 4 de 5 bloques; b.app (4) ya no cabe", f.find("a.app") && !f.find("b.app"));
      CHECK("el rechazo menciona disco lleno", f.errors().size() == 1 && f.errors()[0].find("disco lleno") != std::string::npos);
      CHECK("c.app (1 bloque) si cabe en lo que sobra", f.find("c.app") != nullptr && f.freeBlocks() == 0);
      CHECK("el rechazo no deja bloques reservados de mas", f.find("c.app")->blocks == V({4}));
      CHECK("tras eliminar a.app, el espacio vuelve a estar libre", f.remove("a.app") && f.freeBlocks() == 4); }

    std::cout << "== Formato del CSV ==\n";
    { Env e("windows", "chrome.app,3,20,150,12,/apps,0\n", kHeader, "\r\n"); FileSystem f(e.cfg);
      CHECK("fin de linea de Windows (CRLF)", f.installFromCsv() && f.apps().size() == 1 && f.apps()[0].createTick == 0); }
    { Env e("orden", "7,/apps,chrome.app,2,30,100,4\n",
            "CreateTick,InstallPath,ProcessName,Priority,RequiredMemoryMB,RequiredDiskMB,TicksRequired"); FileSystem f(e.cfg);
      CHECK("las columnas se buscan por nombre, no por posicion",
            f.installFromCsv() && f.apps().size() == 1 && f.apps()[0].createTick == 7 &&
            f.apps()[0].requiredMemoryMB == 30 && f.apps()[0].ticksRequired == 4 && f.apps()[0].priority == 2); }
    { Env e("espacios", " chrome.app , 3 , 20 , 150 , 12 , /apps , 0 \n"); FileSystem f(e.cfg);
      CHECK("espacios alrededor de los valores", f.installFromCsv() && f.apps().size() == 1 && f.apps()[0].name == "chrome.app"); }
    { Env e("bom", "chrome.app,3,20,150,12,/apps,0\n", std::string("\xEF\xBB\xBF") + kHeader); FileSystem f(e.cfg);
      CHECK("encabezado con BOM (UTF-8 de Excel)", f.installFromCsv() && f.apps().size() == 1); }
    { Env e("falta", "chrome.app,3,20\n", "ProcessName,Priority,RequiredMemoryMB"); FileSystem f(e.cfg);
      CHECK("faltan columnas obligatorias: no instala y explica", !f.installFromCsv() && f.errors().size() == 1 && f.apps().empty()); }
    { Env e("vacio", ""); std::ofstream(e.csv, std::ios::trunc).close(); FileSystem f(e.cfg);
      CHECK("CSV vacio", !f.installFromCsv()); }
    { Env e("noexiste", ""); e.cfg.csvPath = T + "/noexiste/no_hay.csv"; FileSystem f(e.cfg);
      CHECK("CSV inexistente", !f.installFromCsv() && !f.errors().empty()); }
    { Env e("soloheader", ""); FileSystem f(e.cfg);
      CHECK("CSV con encabezado y sin filas: 0 apps y no es error", f.installFromCsv() && f.apps().empty() && f.allReleased()); }

    std::cout << "== Mismo nombre en dos rutas ==\n";
    { Env e("dup", "chrome.app,3,20,40,5,/apps,0\nchrome.app,3,20,40,5,/web,0\nchrome.app,3,20,40,5,/apps,0\n");
      FileSystem f(e.cfg); f.installFromCsv();
      CHECK("rutas distintas conviven; la ruta repetida se rechaza", f.apps().size() == 2 && f.errors().size() == 1);
      f.release(0);
      CHECK("no se pisan los PCBInput en Ejecucion",
            fs::exists(e.cfg.executionDir + "/chrome.app.json") && fs::exists(e.cfg.executionDir + "/chrome.app_102.json")); }

    std::cout << "== Nombres alternativos de la muestra del profe (firefox) ==\n";
    { FlatJson j; std::string err; ProcessSpec s;
      parseFlatJson("{\"processName\":\"firefox.app\",\"priority\":2,\"memoryRequiredMB\":20,\"requiredDiskMB\":120,\"ticksRequired\":15,\"status\":\"NEW\"}", j, err);
      CHECK("PCBInput acepta processName / memoryRequiredMB", parsePcbInput(j, s, err) && s.name == "firefox.app" && s.requiredMemoryMB == 20 && s.ticksRequired == 15); }

    std::cout << "== Bitacora ==\n";
    { Env e("log", kSample); std::ostringstream log; e.cfg.log = &log; FileSystem f(e.cfg); f.installFromCsv(); f.release(0);
      CHECK("informa instalacion y envio", log.str().find("instalado /apps/chrome.app") != std::string::npos &&
            log.str().find("enviado a Ejecucion") != std::string::npos); }

    std::cout << "\nResultado: " << passed << " OK, " << failed << " FAIL\n";
    fs::remove_all(T);
    return failed == 0 ? 0 : 1;
}
