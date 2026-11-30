#ifndef GUARD_GENESIS2_TRAINERS_H
#define GUARD_GENESIS2_TRAINERS_H
#include <stdint.h>
#include "genesis2/fauna.h"

struct TrainerMon;
struct G2_TrainerAnchor {
    uint16_t trainer, map, canonical;
    uint8_t x, y;
};
struct G2_TrainerContext {
    struct G2_Habitat habitat;
    uint32_t identity;
    uint16_t used[6];
    uint8_t usedCount, area;
};
/* No allocation or global RNG. Native caller explicitly supplies trainer ID.
 * Returning false leaves the authored entry completely unchanged. */
int G2Trainers_Begin(struct G2_TrainerContext *context, uint16_t trainerId, unsigned trainerClass);
int G2Trainers_Adapt(struct G2_TrainerContext *context, unsigned member,
                     const struct TrainerMon *source, struct TrainerMon *out);
/* Pure selector also used by host verification. */
uint16_t G2Trainers_Select(const struct G2_Habitat *habitat, uint32_t identity,
                          unsigned member, unsigned level, unsigned area,
                          const uint16_t *used, unsigned usedCount);
#endif
