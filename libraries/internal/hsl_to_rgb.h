#ifndef __HSL_TO_RGB_H__
#define __HSL_TO_RGB_H__

typedef struct rgb_color
{
  unsigned char red, green, blue;
} rgb_color;

rgb_color hsl_to_rgb(int hue, int sat=255, int val=255) {
	int r, g, b, base;

	if (sat == 0) { // Achromatic color (gray).
	  r = val;
	  g = val;
	  b = val;
	} else  {
	  base = ((255 - sat) * val)>>8;
	  switch(hue/60) {
		case 0:
		  r = val;
		  g = (((val-base)*hue)/60)+base;
		  b = base;
		  break;
		case 1:
		  r = (((val-base)*(60-(hue%60)))/60)+base;
		  g = val;
		  b = base;
		  break;
		case 2:
		  r = base;
		  g = val;
		  b = (((val-base)*(hue%60))/60)+base;
		  break;
		case 3:
		  r = base;
		  g = (((val-base)*(60-(hue%60)))/60)+base;
		  b = val;
		  break;
		case 4:
		  r = (((val-base)*(hue%60))/60)+base;
		  g = base;
		  b = val;
		  break;
		case 5:
		  r = val;
		  g = base;
		  b = (((val-base)*(60-(hue%60)))/60)+base;
		  break;
	  }
	}
	return (rgb_color){r, g, b};
  }

#endif
