#pragma once
#define PARM_IN       L"-in:"
#define PARM_OUT      L"-out:"
#define PARM_LOG      L"-log:"
#define PARM_ININFO   L"-ininfo"
#define PARM_LT       L"-lt"
#define PARM_IT       L"-it"
#define PARM_TREE     L"-tree"
#define PARM_SEM      L"-sem"
#define PARM_PN       L"-pn"
#define PARM_ASM      L"-asm"
#define PARM_ALL      L"-all"
#define PARM_LEX      L"-lex"
#define PARM_SYN      L"-syn"
#define PARM_CHECK    L"-check"
#define PARM_NOASM    L"-noasm"
#define PARM_CONSOLE  L"-console"
#define PARM_QUIET    L"-quiet"
#define PARM_HELP     L"-help"
#define PARM_RULES    L"-rules"

#define PARM_MAX_SIZE 300
#define PARM_OUT_DEFAULT_EXT L".asm"
#define PARM_LOG_DEFAULT_EXT L".log"

namespace Parm
{
    struct PARM
    {
        wchar_t in[PARM_MAX_SIZE];
        wchar_t out[PARM_MAX_SIZE];
        wchar_t log[PARM_MAX_SIZE];
        bool lt;
        bool it;
        bool tree;
        bool pn;
        bool ininfo;
        bool sem;
        bool asmOut;
        bool all;
        bool lexOnly;
        bool synOnly;
        bool checkOnly;
        bool console;
        bool quiet;
        bool help;
        bool rules;
    };

    PARM getparm(int argc, wchar_t* argv[]);
};