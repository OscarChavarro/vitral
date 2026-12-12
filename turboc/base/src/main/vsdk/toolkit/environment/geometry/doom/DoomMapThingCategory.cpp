#include "vsdk/toolkit/environment/geometry/doom/DoomMapThingCategory.h"

const char* DoomMapThingCategory::name() const
{
    switch ( value ) {
      case PLAYER_START: return "PLAYER_START";
      case DEATHMATCH_START: return "DEATHMATCH_START";
      case TELEPORT_DESTINATION: return "TELEPORT_DESTINATION";
      case MONSTER: return "MONSTER";
      case WEAPON: return "WEAPON";
      case AMMUNITION: return "AMMUNITION";
      case HEALTH: return "HEALTH";
      case ARMOR: return "ARMOR";
      case POWER_UP: return "POWER_UP";
      case KEY: return "KEY";
      case OBSTACLE: return "OBSTACLE";
      case DECORATION: return "DECORATION";
      case GAME_CONTROL: return "GAME_CONTROL";
      default: return "UNKNOWN";
    }
}
