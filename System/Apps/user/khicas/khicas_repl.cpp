/**
 * @file System/Apps/user/khicas/khicas_repl.cpp
 * @brief KhiCAS console REPL entry point.
 *
 * Replaces kcas_main() in External/KhiCAS/khicas/kdisplay.cc, which treats a
 * NULL return from Console_GetLine() (Home/MENU -> Quit) as a memory error and
 * loops indefinitely. Must be compiled with -DKHICAS -DHAVE_CONFIG_H to match
 * the prebuilt libcas/libgmp/libtommath ABI.
 */

#include "config.h"
#include "giacPCH.h"
#include "kdisplay.h"
#include <string.h>

using namespace std;
using namespace giac;

// Defined in External/KhiCAS/khicas/kdisplay.cc (compiled into khicas_lib).
extern giac::context *contextptr;
void quit_save_session();
extern "C" void SetQuitHandler(void (*callback)(void)); // syscalls.h

// Defined in kdisplay.cc but omitted from kdisplay.h.
namespace xcas {
  int restore_session(const char *fname, const giac::context *);
}

int khicas_repl(int isAppli, unsigned short OptionNum)
{
  (void)isAppli;
  (void)OptionNum;

  size_t rambase = 0x02000000 + 4096; // 4096 for the 1bpp screen buffer
  tab16 = (four_int *)rambase;
  tab24 = (six_int *)((size_t)tab16 + 4096);
  tab48 = (twelve_int *)((size_t)tab24 + 16 * 32 * 24);

  char *expr;

  SetQuitHandler(quit_save_session); // automatically save session when exiting

  turtle();
#ifdef TURTLETAB
  turtle_stack_size = 0;
#else
  turtle_stack(); // required to init turtle
#endif

  context ct;
  contextptr = &ct;
  xcas::Console_Init(contextptr);
  giac::_srand(vecteur(0), contextptr);
  xcas::restore_session("session", contextptr);
  xcas::Console_Disp(1, contextptr);
  lang = 0;

  while (1)
  {
    if ((expr = xcas::Console_GetLine(contextptr)) == NULL)
    {
      // Console_GetLine returns NULL on Home/MENU -> Quit.
      xcas::save_session(contextptr);
      xcas::Console_Free();
      giac::release_globals();
      return 0;
    }
    if (strcmp((const char *)expr, "restart") == 0)
    {
      if (confirm(lang ? "Effacer variables?" : "Clear variables?",
                  lang ? "F1: annul,  F6: confirmer" : "F1: cancel,  F6: confirm") != KEY_CTRL_F6)
      {
        xcas::Console_Output((const char *)" cancelled");
        xcas::Console_NewLine(xcas::LINE_TYPE_OUTPUT, 1);
        xcas::Console_Disp(1, contextptr);
        continue;
      }
    }
    if (strcmp((const char *)expr, "=>") == 0 || strcmp((const char *)expr, "=>\n") == 0)
    {
      xcas::save_session(contextptr);
      xcas::Console_Output("Session saved");
    }
    else
      xcas::run((char *)expr, 7, contextptr);
    xcas::Console_NewLine(xcas::LINE_TYPE_OUTPUT, 1);
    xcas::Console_Disp(1, contextptr);
  }
}
