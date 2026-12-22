#include "Weather/RootWeatherData.h"

#include "Farming/RootCropData.h"
#include "GameFramework/Actor.h"

const FRootWeatherCropEffect* URootWeatherData::FindCropEffect(const URootCropData* Crop) const
{
	return CropEffects.FindByPredicate([Crop](const FRootWeatherCropEffect& Effect)
	{
		return Crop && Effect.Crop.Get() == Crop;
	});
}
