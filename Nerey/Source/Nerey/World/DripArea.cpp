#include "World/DripArea.h"

#include "Effects/DripComponent.h"

ADripArea::ADripArea()
{
	Drips = CreateDefaultSubobject<UDripComponent>(TEXT("Drips"));
	SetRootComponent(Drips);
}
