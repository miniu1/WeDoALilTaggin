#ifndef AI_CONFIG_TYPES_H
#define AI_CONFIG_TYPES_H

/* Provider-neutral AI preference enums (no DeepDanbooru includes). */

enum class InterrogateBackend
{
	Both = 0,
	DanbooruOnly = 1,
	ClipOnly = 2
};

/* Which concrete network fills the Primary image interrogation role. */
enum class PrimaryImageBackend
{
	DeepDanbooru = 0,
	WdV3 = 1
};

#endif
