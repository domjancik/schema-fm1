/* Ordered post-mix stages. Time effects lease one fixed line each. Reordering
   changes only the execution order, so a moved delay keeps its history. */
enum { MASTER_SLOTS=4, MASTER_LINES=2, MASTER_SAMPLES=4096 };
typedef struct { uint8_t type, wet, tone; } MasterStage;
typedef struct { uint8_t count; MasterStage stage[MASTER_SLOTS]; uint8_t waiting; } MasterChain;
