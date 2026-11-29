#include "mp.h"

MusicPlayer MP;

int main()
{
	mp_init();
	while (!MP.should_quit_asap)
	{
		mp_advance_frame();
	}
	mp_quit();
	return 0;
}
