#pragma once
#include <cmath>

namespace IGCS
{
	/// <summary>
	/// Relates the depth-of-field settings to a real lens on a full frame (36mm wide) camera, using the field of view of the game camera.
	/// The game camera is a pinhole, so walking a circle with diameter D is the same as having a lens with an aperture diameter of D. All lengths are
	/// in meters, unless stated otherwise.
	/// </summary>
	struct LensCalculator
	{
		float tanHalfHorizontalFoV = 0.0f;
		float metersPerUnit = 0.01f;

		LensCalculator(float fovDegrees, bool fovIsVertical, float aspectRatio, float centimetersPerUnit)
		{
			tanHalfHorizontalFoV = tanf(fovDegrees * 0.5f * 0.01745329252f) * (fovIsVertical ? aspectRatio : 1.0f);
			metersPerUnit = centimetersPerUnit * 0.01f;
		}

		bool isValid() const { return tanHalfHorizontalFoV > 1e-4f && tanHalfHorizontalFoV < 1e4f && metersPerUnit > 0.0f; }
		float getHorizontalFoVDegrees() const { return 2.0f * atanf(tanHalfHorizontalFoV) * 57.295779513f; }
		float getFocalLengthInMm() const { return 18.0f / tanHalfHorizontalFoV; }

		/// Returns the max bokeh size, in game units, which is equal to the aperture diameter of the lens which has the fov of the game camera and the f-number specified
		float getBokehSizeForFNumber(float fNumber) const { return (getFocalLengthInMm() * 0.001f / fNumber) / metersPerUnit; }
		float getFNumberForBokehSize(float maxBokehSize) const { return getFocalLengthInMm() * 0.001f / (maxBokehSize * metersPerUnit); }

		/// Returns the distance to the plane which is in focus. A point at distance z moves D / (2 * z * tan(hfov/2)) of the image width if the camera moves D,
		/// and the focus delta is that movement for the points in focus. Returns 0 if the focus is at infinity (or not set yet).
		float getSubjectDistance(float maxBokehSize, float focusDelta) const
		{
			const float focusDeltaToUse = fabsf(focusDelta);
			return focusDeltaToUse < 1e-6f ? 0.0f : (maxBokehSize * metersPerUnit) / (2.0f * focusDeltaToUse * tanHalfHorizontalFoV);
		}

		/// Calculates the distances between which the blur discs are smaller than 0.03mm on a 36mm wide sensor. farLimit is 0 if it's at infinity
		void getSharpRange(float maxBokehSize, float focusDelta, float& nearLimit, float& farLimit) const
		{
			const float maxBlur = 0.03f / 36.0f;
			const float scale = (maxBokehSize * metersPerUnit) / (2.0f * tanHalfHorizontalFoV);	// blur at distance z is scale * |1/z - 1/subject distance|
			const float focusDeltaToUse = fabsf(focusDelta);
			nearLimit = scale / (focusDeltaToUse + maxBlur);
			farLimit = focusDeltaToUse <= maxBlur ? 0.0f : scale / (focusDeltaToUse - maxBlur);
		}
	};
}
