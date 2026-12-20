#include <algorithm>
#include <type_traits>
#include "destruction_system.h"
#include "game/cosmos/cosmos.h"
#include "game/cosmos/entity_id.h"
#include "game/cosmos/entity_handle.h"
#include "game/cosmos/logic_step.h"
#include "game/cosmos/data_living_one_step.h"

#include "game/messages/collision_message.h"
#include "game/messages/damage_message.h"

#include "game/components/fixtures_component.h"
#include "game/components/shape_circle_component.h"
#include "game/components/resource_node_component.h"
#include "game/cosmos/just_create_entity.h"
#include "game/cosmos/entity_type_traits.h"
#include "game/organization/all_entity_types.h"

void destruction_system::generate_damages_from_forceful_collisions(const logic_step step) const {
	auto& cosm = step.get_cosmos();
	const auto& events = step.get_queue<messages::collision_message>();

	for (const auto& it : events) {
		if (it.type != messages::collision_message::event_type::PRE_SOLVE || it.one_is_sensor) {
			continue;
		}
		
		const auto subject = cosm[it.subject];
		const auto collider = cosm[it.collider];

		if (subject.dead() || collider.dead()) {
			continue;
		}

		const auto& fixtures = subject.get<invariants::fixtures>();

		const auto& data_indices = it.indices.subject;

		if (data_indices.is_set() && fixtures.is_destructible()) {
			//LOG("Destructible fixture was hit.");
			messages::damage_message damage_msg;
			damage_msg.indices = it.indices;

			damage_msg.origin = damage_origin(cosm[it.collider]);
			damage_msg.subject = it.subject;
			damage_msg.impact_velocity = it.collider_impact_velocity;
			damage_msg.normal = damage_msg.impact_velocity;
			damage_msg.point_of_impact = it.point;

			step.post_message(damage_msg);
		}
	}
}

void destruction_system::apply_damages_and_split_fixtures(const logic_step step) const {
	auto& cosm = step.get_cosmos();
	auto& damages = step.get_queue<messages::damage_message>();
	const auto& resource_flavours = cosm.get_common_assets();

	for (auto& damage : damages) {
		if (damage.processed || damage.damage.base <= 0.f) {
			continue;
		}

		const auto subject = cosm[damage.subject];
		if (subject.dead()) {
			continue;
		}

		subject.dispatch_on_having_all<components::resource_node>([&](const auto& typed_subject) {
			using E = entity_type_of<decltype(typed_subject)>;
			if constexpr(std::is_same_v<E, tree>) {
				damage.processed = true;
				return;
			}
			auto& resource = typed_subject.template get<components::resource_node>();
			if (resource.hit_points <= 0.f) {
				return;
			}

			resource.hit_points = std::max(0.f, resource.hit_points - damage.damage.base);
			damage.processed = true;
			if (resource.hit_points > 0.f) {
				return;
			}

			const auto origin = typed_subject.get_logic_transform().pos;
			auto spawn_drops = [&](const constrained_entity_flavour_id<invariants::touch_collectible> flavour, const int count) {
				if (!flavour.is_set()) {
					return;
				}
				for (int i = 0; i < count; ++i) {
					const auto offset = (static_cast<float>(i) - (count - 1) * 0.5f) * 24.f;
					const auto drop_position = origin + vec2(offset, -8.f);
					queue_just_create_entity(
						step,
						entity_flavour_id(flavour),
						[drop_position](entity_handle dropped, logic_step) {
							dropped.set_logic_transform(transformr(drop_position, 0.f));
						}
					);
				}
			};

			using E = entity_type_of<decltype(typed_subject)>;
			if constexpr(std::is_same_v<E, tree>) {
				spawn_drops(resource_flavours.resource_wood_drop, 3);
				step.queue_deletion_of(typed_subject, "Tree destroyed");
			}
			else if constexpr(std::is_same_v<E, rock>) {
				spawn_drops(resource_flavours.resource_stone_drop, 2);
				step.queue_deletion_of(typed_subject, "Rock destroyed");
			}
		});
	}
}