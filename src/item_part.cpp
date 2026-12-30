#include "item_part.h"

#include "cube_state.h"
#include "native_weapon_set.h"

namespace D2RAccess::ItemPart {
MenuPart::Layout Read(MenuPart::Controls controls, const MenuPart::Hand& hand) {
	return ItemLists::Read(controls, hand, {.secondWeaponSet = NativeWeaponSet::SecondSet().value_or(false), .cube = CubeState::Name()});
}
}
