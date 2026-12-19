#include "game/enums/slot_function.h"
#include "augs/string/localization.h"
#include "game/enums/item_category.h"
#include "game/common_state/entity_name_str.h"

entity_name_str get_bbcoded_item_categories(const item_category_flagset& flags) {
	entity_name_str result;

	if (flags.test(item_category::MAGAZINE)) {
		result += augs::localization::tr("item.category.magazine", "Magazine, ");
	}
	if (flags.test(item_category::MUZZLE_ATTACHMENT)) {
		result += augs::localization::tr("item.category.muzzle_attachment", "Muzzle attachment, ");
	}
	if (flags.test(item_category::RAIL_ATTACHMENT)) {
		result += augs::localization::tr("item.category.rail_attachment", "Rail attachment, ");
	}
	if (flags.test(item_category::SHOT_CHARGE)) {
		result += augs::localization::tr("item.category.shot_charge", "Shot charge, ");
	}
	if (flags.test(item_category::BACK_WEARABLE)) {
		result += augs::localization::tr("item.category.back_container", "Back container, ");
	}
	if (flags.test(item_category::BELT_WEARABLE)) {
		result += augs::localization::tr("item.category.belt_wearable", "Belt wearable, ");
	}
	if (flags.test(item_category::TORSO_ARMOR)) {
		result += augs::localization::tr("item.category.torso_armor", "Torso armor, ");
	}

	if (!result.empty()) {
		result = result.substr(0, result.length() - 2);
	}
	else {
		result = augs::localization::tr("item.category.everything", "Everything");
	}

	return result;
}

entity_name_str get_bbcoded_slot_function_name(const slot_function f) {
	switch (f) {
	case slot_function::GUN_CHAMBER:
		return{
			augs::localization::tr("item.slot.chamber", "Chamber"),
		};
	case slot_function::GUN_CHAMBER_MAGAZINE:
		return{
			augs::localization::tr("item.slot.integral_magazine", "Integral magazine"),
		};
	case slot_function::GUN_DETACHABLE_MAGAZINE:
		return{
			augs::localization::tr("item.slot.magazine_slot", "Magazine slot"),
		};
	case slot_function::GUN_RAIL:
		return{
			augs::localization::tr("item.slot.rail", "Rail"),
		};
	case slot_function::GUN_MUZZLE:
		return{
			augs::localization::tr("item.slot.muzzle", "Muzzle"),
		};
	case slot_function::PRIMARY_HAND:
		return{
			augs::localization::tr("item.slot.primary_arm", "Primary arm"),
		};
	case slot_function::SECONDARY_HAND:
		return{
			augs::localization::tr("item.slot.secondary_arm", "Secondary arm"),
		};
	case slot_function::TORSO_ARMOR:
		return{
			augs::localization::tr("item.slot.torso", "Torso"),
		};
	case slot_function::BACK:
		return{
			augs::localization::tr("item.slot.back", "Back"),
		};
	case slot_function::OVER_BACK:
		return{
			augs::localization::tr("item.slot.over_back", "Over back"),
		};
	case slot_function::SHOULDER:
		return{
			augs::localization::tr("item.slot.shoulder", "Shoulder"),
		};
	case slot_function::BELT:
		return{
			augs::localization::tr("item.slot.belt", "Belt"),
		};
	case slot_function::BACK_WEAPON_1:
	case slot_function::BACK_WEAPON_2:
	case slot_function::BACK_WEAPON_3:
		return{
			augs::localization::tr("item.slot.weapon_on_back", "Weapon on back"),
		};
	case slot_function::PERSONAL_DEPOSIT:
		return{
			augs::localization::tr("item.slot.personal_deposit", "Personal deposit"),
		};
	default: return{ augs::localization::tr("item.slot.unknown", "Unknown") };
	}
}

entity_name_str get_bbcoded_slot_function_description(const slot_function f) {
	switch (f) {
	case slot_function::GUN_CHAMBER:
		return{
			augs::localization::tr("item.slot_desc.chamber", "Single charge is inserted here\nprior to being fired.")
		};
	case slot_function::GUN_CHAMBER_MAGAZINE:
		return{
			augs::localization::tr("item.slot_desc.internal_magazine", "Internal storage for charges\nremoving the need for detachable mag.")
		};
	case slot_function::GUN_DETACHABLE_MAGAZINE:
		return{
			augs::localization::tr("item.slot_desc.magazine", "Detachable magazine goes here.")
		};
	case slot_function::GUN_RAIL:
		return{
			" "
		};
	case slot_function::GUN_MUZZLE:
		return{
			augs::localization::tr("item.slot_desc.muzzle", "Various gunshot modifiers go here.")
		};
	case slot_function::PRIMARY_HAND:
		return{
			augs::localization::tr("item.slot_desc.primary_hand", "Primary hand.")
		};
	case slot_function::SECONDARY_HAND:
		return{
			augs::localization::tr("item.slot_desc.secondary_hand", "Secondary hand.")
		};
	case slot_function::TORSO_ARMOR:
		return{
			augs::localization::tr("item.slot_desc.armor", "Clothing or armors go here.")
		};
	case slot_function::BACK:
		return{
			augs::localization::tr("item.slot_desc.backpack", "For backpacks.")
		};
	case slot_function::OVER_BACK:
		return{
			augs::localization::tr("item.slot_desc.heavy", "For bombs and other heavy objects.")
		};
	case slot_function::SHOULDER:
		return{
			augs::localization::tr("item.slot_desc.knives", "For knives.")
		};
	case slot_function::BELT:
		return{
			augs::localization::tr("item.slot_desc.belt", "For defuser kits and other belt-wearables.")
		};
	case slot_function::BACK_WEAPON_1:
	case slot_function::BACK_WEAPON_2:
	case slot_function::BACK_WEAPON_3:
		return{
			augs::localization::tr("item.slot_desc.back_weapon", "For a weapon hung on the back.")
		};
	case slot_function::PERSONAL_DEPOSIT:
		return{
			augs::localization::tr("item.slot_desc.personal", "For several items at most."),
		};
	default: return{ augs::localization::tr("item.slot.unknown", "Unknown") };
	}
}
