/* MSL C99 fmax (the only function of this group the DOL keeps). File name is a guess from its place in the link
   order (between e_rem_pio2.c and k_cos.c). */
#include "float.h"

double fmax(double x, double y) {
    if (x >= y) {
        return x;
    }
    if (x < y) {
        return y;
    }
    if (isnan(x)) {
        return y;
    }
    return x;
}
