#include "aquarium_model.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace aquarium
{
namespace
{
constexpr float food_shelf = height - 4.0f;
constexpr float food_sink_speed = 19.0f;
constexpr float food_bottom_lifetime = 28.0f;
constexpr float growth_per_meal = 14.0f;
constexpr float fullness_per_meal = 0.44f;
constexpr float hungry_threshold = 0.50f;
constexpr float starvation_limit_seconds = 180.0f;
constexpr float seaweed_min_growth = 0.10f;
constexpr float seaweed_bite = 0.30f;
constexpr float seaweed_regrowth_seconds = 260.0f;
constexpr float seaweed_hunger = 0.30f;
constexpr float seaweed_fullness = 0.10f;
constexpr float seaweed_meal_growth = 4.0f;
constexpr float seaweed_starvation_relief = 6.0f;
constexpr float underfed_threshold = seaweed_hunger + seaweed_fullness;
constexpr uint8_t meals_to_breed = 2;
constexpr uint16_t save_version = 4;

const SpeciesInfo species_info[] = {
    {u8"霓虹灯鱼", 26, 12, 120.0f, 15.0f * 60.0f, 38.0f, 145.0f, 105.0f},
    {u8"金鱼", 42, 27, 180.0f, 23.0f * 60.0f, 29.0f, 180.0f, 105.0f},
    {u8"神仙鱼", 55, 42, 250.0f, 32.0f * 60.0f, 24.0f, 220.0f, 105.0f},
    {u8"黄尾蓝魔", 31, 15, 145.0f, 21.0f * 60.0f, 43.0f, 150.0f, 130.0f},
    {u8"黄一字吊", 51, 34, 235.0f, 34.0f * 60.0f, 32.0f, 205.0f, 170.0f},
    {u8"蓝吊", 61, 37, 270.0f, 37.0f * 60.0f, 36.0f, 225.0f, 190.0f},
    {u8"红雷达", 40, 19, 185.0f, 26.0f * 60.0f, 34.0f, 175.0f, 150.0f},
    {u8"红鹦鹉", 45, 32, 220.0f, 32.0f * 60.0f, 29.0f, 200.0f, 165.0f},
    {u8"绿虎皮", 34, 23, 155.0f, 25.0f * 60.0f, 41.0f, 165.0f, 135.0f},
    {u8"紫草莓", 36, 16, 165.0f, 24.0f * 60.0f, 39.0f, 160.0f, 145.0f},
    {u8"黑白小丑", 41, 25, 195.0f, 29.0f * 60.0f, 32.0f, 185.0f, 155.0f},
    {u8"银龙鱼", 68, 25, 285.0f, 39.0f * 60.0f, 27.0f, 230.0f, 205.0f},
};
static_assert(sizeof(species_info) / sizeof(species_info[0]) == static_cast<unsigned>(Species::Count),
              "Each selectable fish needs species data");

constexpr Seaweed starter_seaweed[seaweed_count] = {
    {9, 223, 8, -3, 0.66f, false}, {21, 220, 22, -10, 0.62f, false},
    {30, 219, 27, 8, 0.70f, false}, {34, 223, 16, 17, 0.64f, false},
    {46, 220, 13, 3, 0.60f, false}, {38, 233, 8, -7, 0.66f, true},
    {84, 231, 8, 4, 0.64f, true}, {130, 183, 8, -5, 0.70f, true},
    {199, 211, 13, -7, 0.62f, false}, {223, 233, 9, 5, 0.67f, true},
};

float clamp(float value, float minimum, float maximum)
{
    return std::max(minimum, std::min(maximum, value));
}

struct SwimBounds
{
    int left, right, top, bottom;

    void keepInside(float &x, float &y) const
    {
        x = clamp(x, left, right);
        y = clamp(y, top, bottom);
    }
};

SwimBounds boundsFor(const Fish &fish)
{
    const int fish_width = fish.pixelWidth();
    const int fish_height = fish.pixelHeight();
    return {fish_width / 2, width - (fish_width + 1) / 2,
            fish_height / 2 + 1, height - (fish_height + 1) / 2 - 1};
}

uint16_t toTenths(float seconds)
{
    return static_cast<uint16_t>(seconds * 10.0f + 0.5f);
}
}

const SpeciesInfo &speciesInfo(Species species)
{
    return species_info[static_cast<unsigned>(species)];
}

int Seaweed::segments() const
{
    return static_cast<int>(max_segments * growth + 0.5f);
}

int Seaweed::tipX() const
{
    const int count = segments();
    return x + lean * (count - 1) / count;
}

int Seaweed::tipY() const
{
    return base_y - (segments() - 1) * seaweed_segment_height;
}

float Fish::sizeFraction() const
{
    return 0.44f + 0.56f * std::min(1.0f, growth_seconds / speciesInfo(species).maturity_seconds);
}

int Fish::pixelWidth() const
{
    return static_cast<int>(speciesInfo(species).adult_width * sizeFraction() + 0.5f);
}

int Fish::pixelHeight() const
{
    return static_cast<int>(speciesInfo(species).adult_height * sizeFraction() + 0.5f);
}

bool Fish::canBreed() const
{
    return life == FishLife::Alive && breeding_cooldown <= 0.0f &&
           growth_seconds >= speciesInfo(species).maturity_seconds;
}

float Tank::randomBetween(float minimum, float maximum)
{
    random_state = random_state * 1664525u + 1013904223u;
    const float fraction = (random_state >> 16) / 65535.0f;
    return minimum + (maximum - minimum) * fraction;
}

void Tank::clear(uint32_t seed)
{
    random_state = seed;
    for (Fish &swimmer : fish)
    {
        swimmer = {};
    }
    for (Food &pellet : food)
    {
        pellet = {};
    }
    std::copy_n(starter_seaweed, seaweed_count, seaweed);
}

Fish *Tank::spawn(Species species, float x, float y)
{
    Fish *slot = nullptr;
    for (Fish &swimmer : fish)
    {
        if (swimmer.life == FishLife::Empty)
        {
            slot = &swimmer;
            break;
        }
        if (slot == nullptr && swimmer.life == FishLife::Dying)
        {
            slot = &swimmer;
        }
    }
    if (slot == nullptr)
    {
        return nullptr;
    }

    *slot = {};
    slot->species = species;
    slot->life = FishLife::Alive;
    const SwimBounds bounds = boundsFor(*slot);
    bounds.keepInside(x, y);
    slot->x = x;
    slot->y = y;
    slot->faces_right = x < width / 2;
    slot->vx = slot->faces_right ? 15.0f : -15.0f;
    slot->destination_x = randomBetween(bounds.left, bounds.right);
    slot->destination_y = randomBetween(bounds.top, bounds.bottom);
    slot->lifespan_seconds = speciesInfo(species).lifespan_seconds * randomBetween(0.90f, 1.10f);
    slot->fullness = randomBetween(0.30f, 0.80f);
    return slot;
}

void Tank::reset(uint32_t seed)
{
    clear(seed);
    Fish *tetra = spawn(Species::NeonTetra, 48.0f, 53.0f);
    Fish *schoolmate = spawn(Species::NeonTetra, 102.0f, 84.0f);
    Fish *goldfish = spawn(Species::Goldfish, 181.0f, 123.0f);
    Fish *angelfish = spawn(Species::Angelfish, 126.0f, 166.0f);
    tetra->growth_seconds = 34.0f;
    schoolmate->growth_seconds = 28.0f;
    goldfish->growth_seconds = 63.0f;
    angelfish->growth_seconds = 80.0f;
    tetra->fullness = 0.26f;
    schoolmate->fullness = 0.72f;
    goldfish->fullness = 0.60f;
    angelfish->fullness = 0.83f;
}

void Tank::resetWithRandomFish(uint32_t seed)
{
    clear(seed);
    constexpr unsigned starter_count = 4;
    constexpr unsigned species_count = static_cast<unsigned>(Species::Count);
    static_assert(starter_count <= species_count && starter_count <= fish_capacity,
                  "The tank needs room for distinct starter fish");
    Species available[species_count];
    for (unsigned index = 0; index < species_count; ++index)
    {
        available[index] = static_cast<Species>(index);
    }
    for (unsigned count = 0; count < starter_count; ++count)
    {
        const unsigned remaining = species_count - count;
        const unsigned index = std::min(remaining - 1, static_cast<unsigned>(randomBetween(0, remaining)));
        const Species species = available[index];
        available[index] = available[remaining - 1];
        const float x = randomBetween(37.0f, width - 37.0f);
        const float y = randomBetween(40.0f, height - 62.0f);
        Fish *fish = spawn(species, x, y);
        fish->growth_seconds = speciesInfo(species).maturity_seconds * randomBetween(0.20f, 0.36f);
    }
}

bool Tank::addFish(Species species)
{
    return species < Species::Count &&
           spawn(species, randomBetween(54.0f, width - 54.0f), randomBetween(39.0f, 124.0f)) != nullptr;
}

unsigned Tank::population() const
{
    unsigned count = 0;
    for (const Fish &swimmer : fish)
    {
        if (swimmer.life == FishLife::Alive)
        {
            ++count;
        }
    }
    return count;
}

bool Tank::feed()
{
    unsigned spawned = 0;
    for (Food &pellet : food)
    {
        if (pellet.remaining_seconds <= 0.0f)
        {
            pellet = {randomBetween(20.0f, width - 20.0f), randomBetween(6.0f, 22.0f), food_bottom_lifetime};
            if (++spawned == 5)
            {
                break;
            }
        }
    }
    return spawned != 0;
}

bool Tank::breed()
{
    for (Fish &parent : fish)
    {
        if (!parent.canBreed() || parent.meals_since_breeding < meals_to_breed)
        {
            continue;
        }

        for (Fish &mate : fish)
        {
            if (&mate != &parent && mate.species == parent.species && mate.canBreed())
            {
                if (spawn(parent.species, parent.x - (parent.faces_right ? 14.0f : -14.0f), parent.y + 8.0f) == nullptr)
                {
                    return false;
                }
                parent.breeding_cooldown = mate.breeding_cooldown = speciesInfo(parent.species).breeding_interval;
                parent.meals_since_breeding = mate.meals_since_breeding = 0;
                return true;
            }
        }
    }
    return false;
}

bool Tank::update(float seconds)
{
    const float movement_time = std::min(seconds, 0.1f);
    bool population_changed = false;
    bool claimed[food_capacity] = {};
    for (Food &pellet : food)
    {
        if (pellet.remaining_seconds > 0.0f)
        {
            if (pellet.y < food_shelf)
            {
                pellet.y = std::min(food_shelf, pellet.y + food_sink_speed * movement_time);
            }
            else
            {
                pellet.remaining_seconds = std::max(0.0f, pellet.remaining_seconds - seconds);
            }
        }
    }
    for (Seaweed &plant : seaweed)
    {
        plant.growth = std::min(1.0f, plant.growth + seconds / seaweed_regrowth_seconds);
    }

    for (Fish &swimmer : fish)
    {
        if (swimmer.life == FishLife::Dying)
        {
            swimmer.dying_seconds -= seconds;
            swimmer.y += 11.0f * movement_time;
            boundsFor(swimmer).keepInside(swimmer.x, swimmer.y);
            if (swimmer.dying_seconds <= 0.0f)
            {
                swimmer = {};
            }
            continue;
        }
        if (swimmer.life != FishLife::Alive)
        {
            continue;
        }

        const SpeciesInfo &species = speciesInfo(swimmer.species);
        swimmer.age_seconds += seconds;
        // Count time below the nutrition level a full pellet meal can reach.
        const float time_well_fed = std::max(0.0f, swimmer.fullness - underfed_threshold) * species.digestion_seconds;
        swimmer.fullness = std::max(0.0f, swimmer.fullness - seconds / species.digestion_seconds);
        swimmer.starvation_seconds += std::max(0.0f, seconds - time_well_fed);
        if (swimmer.age_seconds >= swimmer.lifespan_seconds ||
            swimmer.starvation_seconds >= starvation_limit_seconds)
        {
            swimmer.life = FishLife::Dying;
            swimmer.dying_seconds = death_animation_seconds;
            swimmer.vx = swimmer.vy = 0.0f;
            population_changed = true;
            continue;
        }

        swimmer.growth_seconds = std::min(species.maturity_seconds, swimmer.growth_seconds + seconds);
        swimmer.breeding_cooldown = std::max(0.0f, swimmer.breeding_cooldown - seconds);

        Food *target = nullptr;
        if (swimmer.fullness < hungry_threshold)
        {
            const float sight = 55.0f + 52.0f * (1.0f - swimmer.fullness);
            float nearest = sight * sight;
            for (unsigned index = 0; index < food_capacity; ++index)
            {
                Food &pellet = food[index];
                if (!claimed[index] && pellet.remaining_seconds > 0.0f)
                {
                    const float dx = pellet.x - swimmer.x;
                    const float dy = pellet.y - swimmer.y;
                    const float distance = dx * dx + dy * dy;
                    if (distance < nearest)
                    {
                        target = &pellet;
                        nearest = distance;
                    }
                }
            }
            if (target != nullptr)
            {
                claimed[target - food] = true;
            }
        }

        Seaweed *plant_target = nullptr;
        if (target == nullptr && swimmer.fullness < seaweed_hunger)
        {
            float nearest = width * width + height * height;
            for (Seaweed &plant : seaweed)
            {
                if (plant.growth >= seaweed_min_growth + seaweed_bite)
                {
                    const float dx = plant.tipX() - swimmer.x;
                    const float dy = plant.tipY() - swimmer.y;
                    const float distance = dx * dx + dy * dy;
                    if (distance < nearest)
                    {
                        plant_target = &plant;
                        nearest = distance;
                    }
                }
            }
        }

        const bool following_food = target != nullptr || plant_target != nullptr;
        const SwimBounds bounds = boundsFor(swimmer);
        bounds.keepInside(swimmer.destination_x, swimmer.destination_y);
        float dx = swimmer.destination_x - swimmer.x;
        float dy = swimmer.destination_y - swimmer.y;
        float meal_x = 0;
        float meal_y = 0;
        if (following_food)
        {
            meal_x = target != nullptr ? target->x : plant_target->tipX();
            meal_y = target != nullptr ? target->y : plant_target->tipY();
            float target_x = meal_x;
            float target_y = meal_y;
            bounds.keepInside(target_x, target_y);
            dx = target_x - swimmer.x;
            dy = target_y - swimmer.y;
        }
        else if (dx * dx + dy * dy < 5.0f * 5.0f)
        {
            swimmer.destination_x = randomBetween(bounds.left, bounds.right);
            swimmer.destination_y = randomBetween(bounds.top, bounds.bottom);
            dx = swimmer.destination_x - swimmer.x;
            dy = swimmer.destination_y - swimmer.y;
        }

        const float speed = species.swim_speed + (following_food ? 35.0f : 0.0f);
        const float scale = speed / std::max(8.0f, std::sqrt(dx * dx + dy * dy));
        const float blend = 4.0f * movement_time;
        swimmer.vx += (dx * scale - swimmer.vx) * blend;
        swimmer.vy += (dy * scale - swimmer.vy) * blend;
        swimmer.x += swimmer.vx * movement_time;
        swimmer.y += swimmer.vy * movement_time;
        bounds.keepInside(swimmer.x, swimmer.y);
        if (std::abs(swimmer.vx) > 3.0f)
        {
            swimmer.faces_right = swimmer.vx > 0.0f;
        }

        if (following_food)
        {
            const float food_dx = meal_x - swimmer.x;
            const float food_dy = meal_y - swimmer.y;
            const float reach = 9.0f + species.adult_width * swimmer.sizeFraction() * 0.18f;
            if (food_dx * food_dx + food_dy * food_dy <= reach * reach)
            {
                const bool ate_pellet = target != nullptr;
                if (ate_pellet)
                {
                    target->remaining_seconds = 0.0f;
                    swimmer.starvation_seconds = 0.0f;
                    swimmer.meals_since_breeding = std::min(meals_to_breed, uint8_t(swimmer.meals_since_breeding + 1));
                }
                else
                {
                    plant_target->growth = std::max(seaweed_min_growth, plant_target->growth - seaweed_bite);
                    swimmer.starvation_seconds = std::max(0.0f, swimmer.starvation_seconds - seaweed_starvation_relief);
                }
                const float meal_growth = ate_pellet ? growth_per_meal : seaweed_meal_growth;
                const float meal_fullness = ate_pellet ? fullness_per_meal : seaweed_fullness;
                swimmer.growth_seconds = std::min(species.maturity_seconds, swimmer.growth_seconds + meal_growth);
                swimmer.fullness = std::min(1.0f, swimmer.fullness + meal_fullness);
                boundsFor(swimmer).keepInside(swimmer.x, swimmer.y);
            }
        }
    }
    return breed() || population_changed;
}

Tank::Save Tank::snapshot() const
{
    Save save = {};
    save.version = save_version;
    for (const Fish &swimmer : fish)
    {
        if (swimmer.life == FishLife::Alive)
        {
            const uint16_t lifetime = toTenths(swimmer.lifespan_seconds);
            const unsigned index = save.count++;
            save.fish[index] = {std::min(toTenths(swimmer.age_seconds), uint16_t(lifetime - 1)),
                               toTenths(swimmer.growth_seconds), lifetime,
                               toTenths(swimmer.breeding_cooldown), swimmer.species,
                               swimmer.meals_since_breeding};
            save.fullness_thousandths[index] = static_cast<uint16_t>(swimmer.fullness * 1000.0f + 0.5f);
            save.starvation_tenths[index] = std::min(toTenths(swimmer.starvation_seconds),
                                                   uint16_t(toTenths(starvation_limit_seconds) - 1));
        }
    }
    for (unsigned index = 0; index < seaweed_count; ++index)
    {
        save.seaweed_growth_thousandths[index] = static_cast<uint16_t>(seaweed[index].growth * 1000.0f + 0.5f);
    }
    return save;
}

bool Tank::restore(const Save &save, uint32_t seed, std::size_t stored_size)
{
    const bool original = save.version == 1 && stored_size == offsetof(Save, fullness_thousandths);
    const bool fullness_only = save.version == 2 && stored_size == offsetof(Save, starvation_tenths);
    const bool starvation_only = save.version == 3 && stored_size == offsetof(Save, seaweed_growth_thousandths);
    const bool current = save.version == save_version && stored_size == sizeof(Save);
    const bool has_starvation = starvation_only || current;
    if ((!original && !fullness_only && !has_starvation) || save.count > fish_capacity)
    {
        return false;
    }
    for (unsigned index = 0; index < save.count; ++index)
    {
        const FishRecord &record = save.fish[index];
        if (record.species >= Species::Count || record.age_tenths >= record.lifespan_tenths ||
            record.meals_since_breeding > meals_to_breed ||
            (!original && save.fullness_thousandths[index] > 1000) ||
            (has_starvation && save.starvation_tenths[index] >= toTenths(starvation_limit_seconds)))
        {
            return false;
        }
        const SpeciesInfo &species = speciesInfo(record.species);
        if (record.growth_tenths > toTenths(species.maturity_seconds) ||
            record.cooldown_tenths > toTenths(species.breeding_interval) ||
            record.lifespan_tenths < toTenths(species.lifespan_seconds * 0.90f) ||
            record.lifespan_tenths > toTenths(species.lifespan_seconds * 1.10f))
        {
            return false;
        }
    }
    if (current)
    {
        for (uint16_t growth : save.seaweed_growth_thousandths)
        {
            if (growth < seaweed_min_growth * 1000.0f || growth > 1000)
            {
                return false;
            }
        }
    }

    clear(seed);
    for (unsigned index = 0; index < save.count; ++index)
    {
        const FishRecord &record = save.fish[index];
        Fish *swimmer = spawn(record.species, randomBetween(0, width - 1), randomBetween(0, height - 1));
        swimmer->age_seconds = record.age_tenths / 10.0f;
        swimmer->growth_seconds = record.growth_tenths / 10.0f;
        swimmer->lifespan_seconds = record.lifespan_tenths / 10.0f;
        swimmer->breeding_cooldown = record.cooldown_tenths / 10.0f;
        swimmer->meals_since_breeding = record.meals_since_breeding;
        if (!original)
        {
            swimmer->fullness = save.fullness_thousandths[index] / 1000.0f;
        }
        if (has_starvation)
        {
            swimmer->starvation_seconds = save.starvation_tenths[index] / 10.0f;
        }
        boundsFor(*swimmer).keepInside(swimmer->x, swimmer->y);
    }
    if (current)
    {
        for (unsigned index = 0; index < seaweed_count; ++index)
        {
            seaweed[index].growth = save.seaweed_growth_thousandths[index] / 1000.0f;
        }
    }
    return true;
}

bool ShakeDetector::sample(int16_t x, int16_t y, int16_t z, uint32_t now)
{
    constexpr int shake_threshold = 3200;
    constexpr uint32_t max_sample_gap_ms = 160;
    constexpr uint32_t reversal_window_ms = 280;
    constexpr uint32_t feeding_cooldown_ms = 1200;
    const int16_t current[3] = {x, y, z};
    int strongest_change = 0;
    int8_t axis = -1;
    for (int8_t index = 0; index < 3; ++index)
    {
        const int change = static_cast<int>(current[index]) - previous[index];
        previous[index] = current[index];
        if (std::abs(change) > std::abs(strongest_change))
        {
            strongest_change = change;
            axis = index;
        }
    }

    const bool continuous = has_sample && now - sample_time <= max_sample_gap_ms;
    has_sample = true;
    sample_time = now;
    if (!continuous || (has_fed && now - feed_time < feeding_cooldown_ms))
    {
        pulse_axis = -1;
        return false;
    }
    if (std::abs(strongest_change) < shake_threshold)
    {
        return false;
    }

    // A reversal on the same axis distinguishes a shake from a single tilt.
    const bool positive = strongest_change > 0;
    const bool reversed = pulse_axis == axis && pulse_positive != positive &&
                          now - pulse_time <= reversal_window_ms;
    pulse_axis = axis;
    pulse_time = now;
    pulse_positive = positive;
    if (reversed)
    {
        has_fed = true;
        feed_time = now;
        pulse_axis = -1;
    }
    return reversed;
}
}
