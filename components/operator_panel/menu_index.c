#include "menu_index.h"

int menu_index_up(int index, int count)
{
    return index > 0 ? index - 1 : count - 1;
}

int menu_index_down(int index, int count)
{
    return index < count - 1 ? index + 1 : 0;
}
