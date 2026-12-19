/**
 * @file main.cpp
 * @brief ЛР №3: моделирование замкнутой системы с ПИД-регулятором.
 */
#include <cerrno>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <map>
#include <string>
#include "Model.hpp"
#include "PidController.hpp"
#include "Simulation.hpp"

namespace fs = std::filesystem;
#ifndef PLOT_SCRIPT
#define PLOT_SCRIPT "src/plot.py"
#endif

namespace {
bool parseDouble(std::string s, double& out) {
    for (char& c : s) if (c == ',') c = '.';
    char* end = nullptr; errno = 0;
    const double v = std::strtod(s.c_str(), &end);
    if (end == s.c_str() || *end != '\0' || errno == ERANGE || !std::isfinite(v)) return false;
    out = v; return true;
}
std::string readLine(const std::string& prompt) {
    std::cout << prompt;
    std::string s;
    if (!std::getline(std::cin, s)) { std::cout << '\n'; std::exit(0); }
    const auto b=s.find_first_not_of(" \t\r\n"), e=s.find_last_not_of(" \t\r\n");
    return b==std::string::npos ? "" : s.substr(b,e-b+1);
}
double readDouble(const std::string& name, double def) {
    while (true) {
        const auto s=readLine("  "+name+" ["+std::to_string(def)+"]: ");
        if (s.empty()) return def;
        double v=0; if (parseDouble(s,v)) return v;
        std::cout << "  Ошибка: введите конечное число.\n";
    }
}
int readInt(const std::string& name,int def,int lo,int hi) {
    while(true) {
        const auto s=readLine("  "+name+" ["+std::to_string(def)+"]: ");
        if(s.empty()) return def;
        double v=0;
        if(parseDouble(s,v)&&v==std::floor(v)&&v>=lo&&v<=hi) return static_cast<int>(v);
        std::cout<<"  Ошибка: введите целое число от "<<lo<<" до "<<hi<<".\n";
    }
}
void printUsage() {
    std::cout <<
      "Использование: pid_sim [параметры] (без параметров — меню)\n"
      "  --model 1|2|3       номер объекта\n"
      "  --mode A|B          A: фиксированное число шагов; B: до допуска\n"
      "  --n N               число шагов (60)\n"
      "  --eps E --hold H    допуск и число последовательных попаданий в зону\n"
      "  --w W --y0 Y        задание и начальное значение выхода\n"
      "  --a1 A --b1 B --b2 C  коэффициенты модели 1\n"
      "  --a A --b B         коэффициенты модели 2\n"
      "  --a3 A --h H        коэффициенты модели 3\n"
      "  --plant-umin X --plant-umax X  насыщение модели 2\n"
      "  --kp X --ki X --kd X --dt X    коэффициенты ПИД-регулятора\n"
      "  --umin X --umax X   ограничения выхода регулятора\n"
      "  --csv FILE --png FILE  пути таблицы и изображения\n"
      "  --quiet             не выводить таблицу\n"
      "  --help              справка\n";
}
void report(const Model& model,const PidController& pid,double w,const SimConfig& cfg,
            const SimResult& r,bool quiet) {
    std::cout<<"\n=== "<<model.name()<<" | y0 = "<<model.y0()<<" | w = "<<w
      <<" | Kp = "<<pid.kp()<<", Ki = "<<pid.ki()<<", Kd = "<<pid.kd()
      <<", dt = "<<pid.dt()<<" | u in ["<<pid.uMin()<<", "<<pid.uMax()<<"] ===\n";
    if(!quiet) printTable(std::cout,r);
    const Metrics m=computeMetrics(r);
    std::cout<<std::fixed<<std::setprecision(4)
      <<"\nПоказатели: перерегулирование = "<<m.overshootPct<<" %, ошибка в конце = "
      <<m.steadyError<<", время регулирования (±2 %) = ";
    if(m.settlingTime>=0) std::cout<<m.settlingTime<<" тактов\n";
    else std::cout<<"не достигнуто\n";
    if(cfg.mode==SimMode::UntilSettled) {
        if(r.settled) std::cout<<"Установившийся режим достигнут на такте "<<r.settleStep<<".\n";
        else std::cout<<"Допуск не достигнут за "<<cfg.maxSteps<<" тактов.\n";
    }
}
bool buildPlot(const fs::path& csv,const fs::path& png,bool show) {
    std::string args = " \"" + std::string(PLOT_SCRIPT) + "\" single \"" +
                       csv.string() + "\" \"" + png.string() + "\"";
    if (show) args += " --show";
#ifdef _WIN32
    int rc = std::system(("python" + args).c_str());
    if (rc != 0) rc = std::system(("py" + args).c_str());
#else
    const int rc = std::system(("python3" + args).c_str());
#endif
    if (rc != 0) std::cerr << "[!] Не удалось построить график. Установите Python и matplotlib: python -m pip install matplotlib\n";
    return rc == 0;
}
bool validPlant(const PlantParameters& p,int id) {
    if(id==1) return true;
    if(id==2) return p.modelUMin < p.modelUMax;
    if(id==3) return p.a>=0.0 && p.h>0.0;
    return false;
}
int runBatch(int argc,char** argv) {
    std::map<std::string,std::string> opt;
    for(int i=1;i<argc;++i) {
        const std::string a=argv[i];
        if(a=="--help"||a=="-h"){printUsage();return 0;}
        if(a=="--quiet"){opt[a]="1";continue;}
        if(a.rfind("--",0)!=0||i+1>=argc){std::cerr<<"Неизвестный или неполный параметр: "<<a<<"\n";return 2;}
        opt[a]=argv[++i];
    }
    bool ok=true;
    auto num=[&](const char* key,double def) {
        auto it=opt.find(key); if(it==opt.end()) return def;
        double v=0; if(!parseDouble(it->second,v)){std::cerr<<"Неверное число для "<<key<<"\n";ok=false;return def;} return v;
    };
    const double modelNum=num("--model",1);
    if(modelNum!=std::floor(modelNum)||modelNum<1||modelNum>3){std::cerr<<"Модель должна быть 1, 2 или 3.\n";return 2;}
    const int id=static_cast<int>(modelNum);
    PlantParameters pp;
    pp.a1=num("--a1",pp.a1); pp.b1=num("--b1",pp.b1); pp.b2=num("--b2",pp.b2);
    pp.a=num("--a",pp.a); pp.a3=num("--a3",pp.a3); pp.b=num("--b",pp.b); pp.h=num("--h",pp.h);
    pp.y0=num("--y0",pp.y0);
    pp.modelUMin=num("--plant-umin",pp.modelUMin); pp.modelUMax=num("--plant-umax",pp.modelUMax);
    PlantConfig plant=makePlant(id,pp);
    SimConfig cfg;
    const std::string mode=opt.count("--mode")?opt["--mode"]:"A";
    if(mode!="A"&&mode!="a"&&mode!="B"&&mode!="b"){std::cerr<<"--mode должен быть A или B.\n";return 2;}
    cfg.mode=(mode=="B"||mode=="b")?SimMode::UntilSettled:SimMode::FixedSteps;
    const double n=num("--n",60), hold=num("--hold",1);
    cfg.eps=num("--eps",0.05); cfg.maxSteps=10000;
    if(n!=std::floor(n)||n<1||n>100000||hold!=std::floor(hold)||hold<1||hold>100000){std::cerr<<"Некорректные n или hold.\n";return 2;}
    cfg.n=static_cast<int>(n);cfg.hold=static_cast<int>(hold);
    const double w=num("--w",40.0);
    const double defaultKp = id==1 ? 0.8 : (id==2 ? 1.0 : 2.0);
    const double defaultKi = id==1 ? 0.2 : (id==2 ? 0.4 : 0.1);
    const double defaultKd = id==1 ? 0.1 : (id==2 ? 0.1 : 0.0);
    const double kp=num("--kp",defaultKp),ki=num("--ki",defaultKi),kd=num("--kd",defaultKd),dt=num("--dt",1.0);
    const double umin=num("--umin",plant.uMin),umax=num("--umax",plant.uMax);
    if(!ok)return 2;
    if(!validPlant(pp,id)||cfg.eps<=0||dt<=0||umin>umax){std::cerr<<"Некорректные параметры модели, eps, dt или ограничения u.\n";return 2;}
    PidController pid(kp,ki,kd,dt,umin,umax);
    const SimResult r=simulate(*plant.model,pid,w,cfg);
    report(*plant.model,pid,w,cfg,r,opt.count("--quiet")>0);
    fs::path csv=opt.count("--csv")?fs::path(opt["--csv"]):fs::path("results")/("model"+std::to_string(id)+".csv");
    fs::path png=opt.count("--png")?fs::path(opt["--png"]):csv; png.replace_extension(".png");
    if(csv.has_parent_path())fs::create_directories(csv.parent_path());
    if(png.has_parent_path())fs::create_directories(png.parent_path());
    if(!writeCsv(csv.string(),r)){std::cerr<<"Не удалось записать "<<csv.string()<<"\n";return 1;}
    std::cout<<"Таблица сохранена: "<<csv.string()<<"\n";
    buildPlot(csv,png,false);
    return 0;
}
int runInteractive() {
    std::cout<<"Лабораторная работа №3. ПИД-регулятор (вариант 10)\n"
             <<"Пустой ввод означает значение по умолчанию.\n";
    fs::create_directories("results");
    while(true) {
        std::cout<<"\nОбъект управления:\n"
          <<"  1 - y(t+1)=a1*y(t)+b1*u(t)+b2*u(t-2)\n"
          <<"  2 - y(t+1)=a*y(t)+b*sat(u(t))\n"
          <<"  3 - dy/dt=-a*y^2+u (метод Эйлера)\n";
        const int id=readInt("Номер модели",1,1,3);
        PlantParameters pp;
        std::cout<<"Параметры математической модели:\n";
        if(id==1){pp.a1=readDouble("a1",pp.a1);pp.b1=readDouble("b1",pp.b1);pp.b2=readDouble("b2",pp.b2);}
        if(id==2){pp.a=readDouble("a",pp.a);pp.b=readDouble("b",pp.b);
            pp.modelUMin=readDouble("нижняя граница насыщения",pp.modelUMin);
            pp.modelUMax=readDouble("верхняя граница насыщения",pp.modelUMax);}
        if(id==3){pp.a3=readDouble("a",pp.a3);pp.h=readDouble("h",pp.h);}
        pp.y0=readDouble("начальное значение сигнала y(0)",pp.y0);
        if(!validPlant(pp,id)){std::cout<<"Ошибка параметров (для модели 2 Umin < Umax; для модели 3 a >= 0 и h > 0). Повторите ввод.\n";continue;}
        PlantConfig plant=makePlant(id,pp);
        std::cout<<"Режим симуляции:\n  1 - фиксированное число шагов\n  2 - до попадания ошибки в допуск\n";
        SimConfig cfg;
        cfg.mode=readInt("Режим",1,1,2)==1?SimMode::FixedSteps:SimMode::UntilSettled;
        if(cfg.mode==SimMode::FixedSteps)cfg.n=readInt("n",100,1,100000);
        else {cfg.eps=readDouble("eps",0.05);cfg.hold=readInt("число тактов в допуске",5,1,100000);
            if(cfg.eps<=0){std::cout<<"eps должен быть положительным.\n";continue;}}
        std::cout<<"Параметры задания и ПИД-регулятора:\n";
        const double w=readDouble("заданное значение w",40.0);
        const double defaultKp = id==1 ? 0.8 : (id==2 ? 1.0 : 2.0);
        const double defaultKi = id==1 ? 0.2 : (id==2 ? 0.4 : 0.1);
        const double defaultKd = id==1 ? 0.1 : (id==2 ? 0.1 : 0.0);
        const double kp=readDouble("Kp",defaultKp),ki=readDouble("Ki",defaultKi),kd=readDouble("Kd",defaultKd);
        const double dt=readDouble("dt",1.0);
        const double umin=readDouble("Umin регулятора",plant.uMin),umax=readDouble("Umax регулятора",plant.uMax);
        if(dt<=0||umin>umax){std::cout<<"dt должен быть > 0, Umin не должен превышать Umax.\n";continue;}
        PidController pid(kp,ki,kd,dt,umin,umax);
        const SimResult r=simulate(*plant.model,pid,w,cfg);
        report(*plant.model,pid,w,cfg,r,false);
        const std::string stem="model"+std::to_string(id)+"_w"+std::to_string(w)+"_y0_"+std::to_string(pp.y0);
        const fs::path csv=fs::path("results")/(stem+".csv");
        const fs::path png=fs::path("results")/(stem+".png");
        if(writeCsv(csv.string(),r)){
            std::cout<<"Таблица сохранена: "<<csv.string()<<"\n";
            if(buildPlot(csv,png,true))std::cout<<"Изображение сохранено: "<<png.string()<<"\n";
        } else std::cerr<<"Не удалось сохранить CSV.\n";
        const std::string again=readLine("\nЗапустить ещё раз? (y/n) [n]: ");
        if(again!="y"&&again!="Y")break;
    }
    return 0;
}
}
int main(int argc,char** argv){return argc>1?runBatch(argc,argv):runInteractive();}
