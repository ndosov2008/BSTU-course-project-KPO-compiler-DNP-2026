#include "stdafx.h"
#include "Parm.h"
#include "Error.h"

namespace Parm
{
    PARM getparm(int argc, wchar_t* argv[])
    {
        PARM parm = {};
        bool in_found = false;

        for (int i = 1; i < argc; ++i)
        {
            if (wcscmp(argv[i], PARM_HELP) == 0 || wcscmp(argv[i], L"--help") == 0 || wcscmp(argv[i], L"/?") == 0)
            {
                parm.help = true;
            }
            else if (wcsstr(argv[i], PARM_IN) == argv[i])
            {
                const wchar_t* value = argv[i] + wcslen(PARM_IN);
                if (wcslen(value) >= PARM_MAX_SIZE) throw Error::geterror(104);
                wcscpy_s(parm.in, PARM_MAX_SIZE, value);
                in_found = true;
            }
            else if (wcsstr(argv[i], PARM_OUT) == argv[i])
            {
                const wchar_t* value = argv[i] + wcslen(PARM_OUT);
                if (wcslen(value) >= PARM_MAX_SIZE) throw Error::geterror(104);
                wcscpy_s(parm.out, PARM_MAX_SIZE, value);
            }
            else if (wcsstr(argv[i], PARM_LOG) == argv[i])
            {
                const wchar_t* value = argv[i] + wcslen(PARM_LOG);
                if (wcslen(value) >= PARM_MAX_SIZE) throw Error::geterror(104);
                wcscpy_s(parm.log, PARM_MAX_SIZE, value);
            }
            else if (wcscmp(argv[i], PARM_ININFO) == 0)  parm.ininfo = true;
            else if (wcscmp(argv[i], PARM_LT) == 0)      parm.lt = true;
            else if (wcscmp(argv[i], PARM_IT) == 0)      parm.it = true;
            else if (wcscmp(argv[i], PARM_TREE) == 0)    parm.tree = true;
            else if (wcscmp(argv[i], PARM_SEM) == 0)     parm.sem = true;
            else if (wcscmp(argv[i], PARM_PN) == 0)      parm.pn = true;
            else if (wcscmp(argv[i], PARM_ASM) == 0)     parm.asmOut = true;
            else if (wcscmp(argv[i], PARM_ALL) == 0)     parm.all = true;
            else if (wcscmp(argv[i], PARM_LEX) == 0)     parm.lexOnly = true;
            else if (wcscmp(argv[i], PARM_SYN) == 0)     parm.synOnly = true;
            else if (wcscmp(argv[i], PARM_CHECK) == 0 || wcscmp(argv[i], PARM_NOASM) == 0) parm.checkOnly = true;
            else if (wcscmp(argv[i], PARM_CONSOLE) == 0) parm.console = true;
            else if (wcscmp(argv[i], PARM_QUIET) == 0)   parm.quiet = true;
            else if (wcscmp(argv[i], PARM_RULES) == 0)   parm.rules = true;
        }

        if (parm.help) return parm;

        if (parm.all)
        {
            parm.ininfo = true;
            parm.lt = true;
            parm.it = true;
            parm.tree = true;
            parm.sem = true;
            parm.pn = true;
            parm.asmOut = true;
            parm.rules = true;
        }

        if (parm.console)
        {
            parm.ininfo = true;
            parm.lt = true;
            parm.it = true;
            parm.sem = true;
            parm.pn = true;
        }

        if (!in_found) throw Error::geterror(100);

        if (parm.out[0] == L'\0')
        {
            wcscpy_s(parm.out, PARM_MAX_SIZE, parm.in);
            wcscat_s(parm.out, PARM_MAX_SIZE, PARM_OUT_DEFAULT_EXT);
        }
        if (parm.log[0] == L'\0')
        {
            wcscpy_s(parm.log, PARM_MAX_SIZE, parm.in);
            wcscat_s(parm.log, PARM_MAX_SIZE, PARM_LOG_DEFAULT_EXT);
        }

        return parm;
    }
}