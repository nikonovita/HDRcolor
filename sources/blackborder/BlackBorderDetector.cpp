#include <iostream>
#include <utils/Logger.h>

// BlackBorders includes
#include <blackborder/BlackBorderDetector.h>
#include <cmath>

using namespace hyperhdr;

BlackBorderDetector::BlackBorderDetector(double threshold, bool detectWhite, double whiteThreshold)
	: _blackborderThreshold(calculateThreshold(threshold))
	, _detectWhite(detectWhite)
	, _whiteborderThreshold(255 - calculateThreshold(whiteThreshold))
{
}

uint8_t BlackBorderDetector::calculateThreshold(double threshold)
{
	int rgbThreshold = int(std::ceil(threshold * 255));

	if (rgbThreshold < 0)
		rgbThreshold = 0;
	else if (rgbThreshold > 255)
		rgbThreshold = 255;

	uint8_t blackborderThreshold = uint8_t(rgbThreshold);

	return blackborderThreshold;
}

bool BlackBorder::operator== (const BlackBorder& other) const
{
	if (unknown)
	{
		return other.unknown;
	}

	return (other.unknown == false) && (horizontalSize == other.horizontalSize) && (verticalSize == other.verticalSize);
}

BlackBorder BlackBorderDetector::process(const Image<ColorRgb>& image) const
{
	// test centre and 33%, 66% of width/height
	// 33 and 66 will check left and top
	// centre will check right and bottom sides
	int width = image.width();
	int height = image.height();
	int width33percent = width / 3;
	int height33percent = height / 3;
	int width66percent = width33percent * 2;
	int height66percent = height33percent * 2;
	int xCenter = width / 2;
	int yCenter = height / 2;


	int firstNonBorderXPixelIndex = -1;
	int firstNonBorderYPixelIndex = -1;

	width--; // remove 1 pixel to get end pixel index
	height--;

	// find first X pixel of the image
	for (int x = 0; x < width33percent; ++x)
	{
		if (!isBorder(image((width - x), yCenter))
			|| !isBorder(image(x, height33percent))
			|| !isBorder(image(x, height66percent)))
		{
			firstNonBorderXPixelIndex = x;
			break;
		}
	}

	// find first Y pixel of the image
	for (int y = 0; y < height33percent; ++y)
	{
		if (!isBorder(image(xCenter, (height - y)))
			|| !isBorder(image(width33percent, y))
			|| !isBorder(image(width66percent, y)))
		{
			firstNonBorderYPixelIndex = y;
			break;
		}
	}

	// Construct result
	BlackBorder detectedBorder{};

	detectedBorder.unknown = firstNonBorderXPixelIndex == -1 || firstNonBorderYPixelIndex == -1;
	detectedBorder.horizontalSize = firstNonBorderYPixelIndex;
	detectedBorder.verticalSize = firstNonBorderXPixelIndex;

	return detectedBorder;
}


///
/// classic detection mode (topleft single line mode)
BlackBorder BlackBorderDetector::process_classic(const Image<ColorRgb>& image) const
{
	// only test the topleft third of the image
	int width = image.width() / 3;
	int height = image.height() / 3;
	int maxSize = std::max(width, height);

	int firstNonBorderXPixelIndex = -1;
	int firstNonBorderYPixelIndex = -1;

	// find some pixel of the image
	for (int i = 0; i < maxSize; ++i)
	{
		int x = std::min(i, width);
		int y = std::min(i, height);

		const ColorRgb& color = image(x, y);
		if (!isBorder(color))
		{
			firstNonBorderXPixelIndex = x;
			firstNonBorderYPixelIndex = y;
			break;
		}
	}

	// expand image to the left
	for (; firstNonBorderXPixelIndex > 0; --firstNonBorderXPixelIndex)
	{
		const ColorRgb& color = image(firstNonBorderXPixelIndex - 1, firstNonBorderYPixelIndex);
		if (isBorder(color))
		{
			break;
		}
	}

	// expand image to the top
	for (; firstNonBorderYPixelIndex > 0; --firstNonBorderYPixelIndex)
	{
		const ColorRgb& color = image(firstNonBorderXPixelIndex, firstNonBorderYPixelIndex - 1);
		if (isBorder(color))
		{
			break;
		}
	}

	// Construct result
	BlackBorder detectedBorder{};

	detectedBorder.unknown = firstNonBorderXPixelIndex == -1 || firstNonBorderYPixelIndex == -1;
	detectedBorder.horizontalSize = firstNonBorderYPixelIndex;
	detectedBorder.verticalSize = firstNonBorderXPixelIndex;

	return detectedBorder;
}


///
/// letterbox detection mode (5lines top-bottom only detection)
BlackBorder BlackBorderDetector::process_letterbox(const Image<ColorRgb>& image) const
{
	// test center and 25%, 75% of width
	// 25 and 75 will check both top and bottom
	// center will only check top (minimise false detection of captions)
	int width = image.width();
	int height = image.height();
	int width25percent = width / 4;
	int height33percent = height / 3;
	int width75percent = width25percent * 3;
	int xCenter = width / 2;


	int firstNonBorderYPixelIndex = -1;

	height--; // remove 1 pixel to get end pixel index

	// find first Y pixel of the image
	for (int y = 0; y < height33percent; ++y)
	{
		if (!isBorder(image(xCenter, y))
			|| !isBorder(image(width25percent, y))
			|| !isBorder(image(width75percent, y))
			|| !isBorder(image(width25percent, (height - y)))
			|| !isBorder(image(width75percent, (height - y))))
		{
			firstNonBorderYPixelIndex = y;
			break;
		}
	}

	// Construct result
	BlackBorder detectedBorder{};

	detectedBorder.unknown = firstNonBorderYPixelIndex == -1;
	detectedBorder.horizontalSize = firstNonBorderYPixelIndex;
	detectedBorder.verticalSize = 0;

	return detectedBorder;
}

///
/// osd detection mode (find x then y at detected x to avoid changes by osd overlays)
BlackBorder BlackBorderDetector::process_osd(const Image<ColorRgb>& image) const
{
	// find X position at height33 and height66 we check from the left side, Ycenter will check from right side
	// then we try to find a pixel at this X position from top and bottom and right side from top
	int width = image.width();
	int height = image.height();
	int width33percent = width / 3;
	int height33percent = height / 3;
	int height66percent = height33percent * 2;
	int yCenter = height / 2;


	int firstNonBorderXPixelIndex = -1;
	int firstNonBorderYPixelIndex = -1;

	width--; // remove 1 pixel to get end pixel index
	height--;

	// find first X pixel of the image
	int x;
	for (x = 0; x < width33percent; ++x)
	{
		if (!isBorder(image((width - x), yCenter))
			|| !isBorder(image(x, height33percent))
			|| !isBorder(image(x, height66percent)))
		{
			firstNonBorderXPixelIndex = x;
			break;
		}
	}

	// find first Y pixel of the image
	for (int y = 0; y < height33percent; ++y)
	{
		// left side top + left side bottom + right side top  +  right side bottom
		if (!isBorder(image(x, y))
			|| !isBorder(image(x, (height - y)))
			|| !isBorder(image((width - x), y))
			|| !isBorder(image((width - x), (height - y))))
		{
			//					std::cout << "y " << y << " lt " << int(isBorder(color1)) << " lb " << int(isBorder(color2)) << " rt " << int(isBorder(color3)) << " rb " << int(isBorder(color4)) << std::endl;
			firstNonBorderYPixelIndex = y;
			break;
		}
	}

	// Construct result
	BlackBorder detectedBorder{};
	detectedBorder.unknown = firstNonBorderXPixelIndex == -1 || firstNonBorderYPixelIndex == -1;
	detectedBorder.horizontalSize = firstNonBorderYPixelIndex;
	detectedBorder.verticalSize = firstNonBorderXPixelIndex;
	return detectedBorder;
}
