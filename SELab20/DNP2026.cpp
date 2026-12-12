#include "stdafx.h"
#include <sstream>
#include <fstream>
#include <iomanip>
#include "Error.h"
#include "Parm.h"
#include "Log.h"
#include "In.h"
#include "LT.h"
#include "IT.h"
#include "Lexer.h"
#include "MFST.h"
#include "Semantic.h"
#include "PolishNotation.h"
#include "CodeGen.h"

namespace
{
    struct CoutSilencer
    {
        std::ostringstream sink;
        std::streambuf* oldBuf = nullptr;
        bool active = false;

        explicit CoutSilencer(bool silence) : active(silence)
        {
            if (active) oldBuf = std::cout.rdbuf(sink.rdbuf());
        }
        ~CoutSilencer()
        {
            if (active && oldBuf) std::cout.rdbuf(oldBuf);
        }
    };

    void printHelp()
    {
        std::cout << "=== Компилятор DNP-2026 — список команд ===\n\n";
        std::cout << "Основные параметры:\n";
        std::cout << "  -in:<файл>    Исходный файл программы (обязателен)\n";
        std::cout << "  -out:<файл>   Выходной .asm файл (по умолчанию <in>.asm)\n";
        std::cout << "  -log:<файл>   Файл протокола (по умолчанию <in>.log)\n\n";

        std::cout << "Вывод этапов компиляции:\n";
        std::cout << "  -ininfo       Статистика и обработанный текст после In::getin\n";
        std::cout << "  -lt           Таблица лексем (в консоль и .log)\n";
        std::cout << "  -it           Таблица идентификаторов (в консоль и .log)\n";
        std::cout << "  -tree         Трасса синтаксического анализа (дерево разбора)\n";
        std::cout << "  -rules        Дерево разбора (только сработавшие правила построчно)\n";
        std::cout << "  -sem          Отчёт семантического анализа\n";
        std::cout << "  -pn           Выражения после преобразования в ПОЛИЗ\n";
        std::cout << "  -asm          Вывести сгенерированный MASM-код в консоль\n";
        std::cout << "  -all          Включить весь подробный вывод сразу\n\n";

        std::cout << "Режимы остановки на этапе:\n";
        std::cout << "  -lex          Только лексический анализ\n";
        std::cout << "  -syn          Лексический + синтаксический анализ\n";
        std::cout << "  -check        Все проверки без генерации .asm (синоним: -noasm)\n\n";

        std::cout << "Служебные команды:\n";
        std::cout << "  -console      Вывести основные таблицы и этапы в консоль\n";
        std::cout << "  -quiet        Тихий режим (только ошибки или итоговый статус)\n";
        std::cout << "  -help         Показать эту справку\n\n";

        std::cout << "Примеры запуска:\n";
        std::cout << "  DNP2026.exe -in:test.txt\n";
        std::cout << "  DNP2026.exe -in:test.txt -lt -it\n";
        std::cout << "  DNP2026.exe -in:test.txt -tree -pn\n";
        std::cout << "  DNP2026.exe -in:test.txt -check -sem\n";
        std::cout << "  DNP2026.exe -in:test.txt -all\n";
    }

    void printInInfo(const In::IN& in)
    {
        std::cout << "\n---- Исходные данные (-ininfo) ----\n";
        std::cout << "Символов: " << in.size
            << " | Строк: " << in.lines
            << " | Пропущено: " << in.ignor << "\n";
        std::cout << "Текст: " << in.text << "\n";
    }

    void printLexTable(const LT::LexTable& lt)
    {
        std::cout << "\n---- Таблица лексем (-lt) ----\n";
        int curLine = -1;
        for (int i = 0; i < lt.size; ++i)
        {
            if (lt.table[i].sn != curLine)
            {
                if (curLine != -1) std::cout << "\n";
                curLine = lt.table[i].sn;
                std::cout << std::setw(3) << curLine << ": ";
            }
            std::cout << lt.table[i].lexema[0];
        }
        std::cout << "\nВсего лексем: " << lt.size << "\n";
    }

    const char* dataTypeName(IT::IDDATATYPE t)
    {
        switch (t)
        {
        case IT::SHORT: return "short";
        case IT::CHAR:  return "char";
        case IT::STR:   return "string";
        case IT::VOID:  return "void";
        default:        return "?";
        }
    }

    const char* idTypeName(IT::IDTYPE t)
    {
        switch (t)
        {
        case IT::V: return "V";
        case IT::F: return "F";
        case IT::P: return "P";
        case IT::L: return "L";
        case IT::S: return "S";
        default:    return "?";
        }
    }

    void printIdTable(const IT::IdTable& it)
    {
        std::cout << "\n---- Таблица идентификаторов (-it) ----\n";
        std::cout << std::left
            << std::setw(5) << "Idx"
            << std::setw(18) << "Имя"
            << std::setw(14) << "Область"
            << std::setw(8) << "Тип"
            << std::setw(6) << "Вид"
            << std::setw(8) << "Поз.LT"
            << "Значение\n";
        std::cout << std::string(70, '-') << "\n";

        for (int i = 0; i < it.size; ++i)
        {
            const IT::Entry& e = it.table[i];
            std::cout << std::left
                << std::setw(5) << i
                << std::setw(18) << e.id
                << std::setw(14) << (e.scope[0] ? e.scope : "-")
                << std::setw(8) << dataTypeName(e.iddatatype)
                << std::setw(6) << idTypeName(e.idtype)
                << std::setw(8) << e.idxfirstLE;

            if (e.idtype == IT::L)
            {
                if (e.iddatatype == IT::SHORT) std::cout << e.value.vshort;
                else if (e.iddatatype == IT::CHAR) std::cout << "'" << e.value.vchar << "'";
                else if (e.iddatatype == IT::STR) std::cout << "\"" << e.value.vstr.str << "\"";
            }
            else
            {
                std::cout << "-";
            }
            std::cout << "\n";
        }
        std::cout << "Всего записей: " << it.size << "\n";
    }

    void printSemReport(const IT::IdTable& it)
    {
        int funcs = 0, stdFuncs = 0, params = 0, vars = 0, lits = 0;
        for (int i = 0; i < it.size; ++i)
        {
            switch (it.table[i].idtype)
            {
            case IT::F: funcs++; break;
            case IT::S: stdFuncs++; break;
            case IT::P: params++; break;
            case IT::V: vars++; break;
            case IT::L: lits++; break;
            default: break;
            }
        }
        std::cout << "\n---- Отчёт семантического анализа (-sem) ----\n";
        std::cout << "Пользовательских функций: " << funcs << "\n";
        std::cout << "Стандартных функций:      " << stdFuncs << "\n";
        std::cout << "Параметров:               " << params << "\n";
        std::cout << "Переменных:               " << vars << "\n";
        std::cout << "Литералов:                " << lits << "\n";
    }

    void printAsmFile(const wchar_t* path)
    {
        std::ifstream fin(path);
        if (!fin.is_open()) return;
        std::cout << "\n---- Сгенерированный MASM-код (-asm) ----\n";
        std::string line;
        while (std::getline(fin, line))
            std::cout << line << "\n";
    }
}

int wmain(int argc, wchar_t* argv[])
{
    setlocale(LC_ALL, "ru");
    Log::LOG log = Log::INITLOG;
    Parm::PARM parm = {};

    try
    {
        parm = Parm::getparm(argc, argv);
        if (parm.help)
        {
            printHelp();
            system("pause");
            return 0;
        }

        log = Log::getlog(parm.log);
        Log::WriteLog(log);
        Log::WriteParm(log, parm);

        In::IN in = In::getin(parm.in);
        Log::WriteIn(log, in);
        if (parm.ininfo && !parm.quiet) printInInfo(in);

        LT::LexTable lextable = LT::Create(LT_MAXSIZE);
        IT::IdTable idtable = IT::Create(TI_MAXSIZE);

        auto cleanup = [&]()
            {
                LT::Delete(lextable);
                IT::Delete(idtable);
                delete[] in.text;
            };

        // 1. Лексический анализ
        Lexer::lexicalAnalysis(in, lextable, idtable);
        if (parm.lt)
        {
            Log::WriteLexTable(log, lextable);
            if (!parm.quiet) printLexTable(lextable);
        }
        if (parm.it)
        {
            Log::WriteIdTable(log, idtable);
            if (!parm.quiet) printIdTable(idtable);
        }

        if (parm.lexOnly)
        {
            if (!parm.quiet) std::cout << "Лексический анализ завершен (-lex).\n";
            cleanup();
            Log::Close(log);
            system("pause");
            return 0;
        }

        // 2. Синтаксический анализ
        MFST::traceEnabled = (parm.tree && !parm.quiet);
        if (MFST::traceEnabled)
        {
            MFST_TRACE_START
        }
        MFST::Mfst mfst(lextable, GRB::getGreibach());
        bool syntaxOk = mfst.start();
        if (!syntaxOk)
        {
            Log::WriteLine(log, (char*)"Синтаксический анализ завершен с ошибками.", (char*)"");
            cleanup();
            throw Error::geterror(600);
        }

        if ((parm.rules || parm.tree) && !parm.quiet)
        {
            mfst.printrules();
        }

        if (parm.synOnly)
        {
            if (!parm.quiet) std::cout << "Синтаксический анализ выполнен без ошибок (-syn).\n";
            cleanup();
            Log::Close(log);
            system("pause");
            return 0;
        }

        // 3. Семантический анализ
        Semantic::analyze(lextable, idtable);
        if (!parm.quiet) std::cout << "Семантический анализ выполнен без ошибок.\n";
        if (parm.sem && !parm.quiet) printSemReport(idtable);

        if (parm.checkOnly)
        {
            if (!parm.quiet) std::cout << "Проверка завершена без генерации .asm (-check).\n";
            cleanup();
            Log::Close(log);
            system("pause");
            return 0;
        }

        // 4. Преобразование выражений в ПОЛИЗ
        {
            CoutSilencer silencer(!parm.pn || parm.quiet);
            ConvertAllExpressions(lextable, idtable);
        }
        if (parm.pn)
        {
            Log::WriteLine(log, (char*)"---- Таблица лексем после ПОЛИЗ ----", (char*)"");
            Log::WriteLexTable(log, lextable);
        }

        // 5. Генерация кода MASM
        CodeGen::generate(lextable, idtable, parm.out);
        if (parm.asmOut && !parm.quiet) printAsmFile(parm.out);

        if (parm.quiet)
            std::cout << "Компиляция успешна.\n";
        else
            std::cout << "Генерация кода MASM успешно завершена.\n";

        cleanup();
    }
    catch (Error::ERROR e)
    {
        Log::WriteError(log, e);
        std::cout << "Ошибка " << e.id << ": " << e.message << std::endl;
        if (e.inext.line != -1)
            std::cout << "  строка " << e.inext.line << ", позиция " << e.inext.col << std::endl;
    }
    catch (const std::exception& ex)
    {
        Error::ERROR e = Error::geterror(1);
        Log::WriteError(log, e);
        std::cout << "Ошибка " << e.id << ": " << e.message << " (" << ex.what() << ")" << std::endl;
    }
    catch (...)
    {
        Error::ERROR e = Error::geterror(1);
        Log::WriteError(log, e);
        std::cout << "Ошибка " << e.id << ": " << e.message << std::endl;
    }

    Log::Close(log);
    system("pause");
    return 0;
}