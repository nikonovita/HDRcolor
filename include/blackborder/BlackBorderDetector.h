#pragma once

#include <image/Image.h>

namespace hyperhdr
{
	struct BlackBorder
	{
		bool unknown;
		int horizontalSize;
		int verticalSize;
		bool operator== (const BlackBorder& other) const;
	};

	class BlackBorderDetector
	{
	public:
		BlackBorderDetector(double threshold, bool detectWhite = false, double whiteThreshold = 0.05);
		static uint8_t calculateThreshold(double blackborderThreshold);
		BlackBorder process(const Image<ColorRgb>& image) const;
		BlackBorder process_classic(const Image<ColorRgb>& image) const;
		BlackBorder process_osd(const Image<ColorRgb>& image) const;
		BlackBorder process_letterbox(const Image<ColorRgb>& image) const;

	private:
		inline bool isBorder(const ColorRgb& color) const
		{
			const bool isBlack = (color.red < _blackborderThreshold) && (color.green < _blackborderThreshold) && (color.blue < _blackborderThreshold);
			const bool isWhite = _detectWhite && (color.red >= _whiteborderThreshold) && (color.green >= _whiteborderThreshold) && (color.blue >= _whiteborderThreshold);
			return isBlack || isWhite;
		}

	private:
		const uint8_t _blackborderThreshold;
		const bool _detectWhite;
		const uint8_t _whiteborderThreshold;
	};
}
