#include <math.h>
#include <stdio.h>

/* Variant 10: Automatic-differentiation-like dual number to get Ai'(x) from proxy Ai(x). */

typedef struct { double val, der; } dual;

static dual dual_add(dual a, dual b) { return (dual){a.val + b.val, a.der + b.der}; }
static dual dual_mul(dual a, dual b) {
    return (dual){a.val * b.val, a.der * b.val + a.val * b.der};
}
static dual dual_sin(dual a) {
    return (dual){sin(a.val), cos(a.val) * a.der};
}
static dual dual_pow(dual a, double p) {
    double v = pow(a.val, p);
    return (dual){v, p * pow(a.val, p - 1.0) * a.der};
}

static dual airy_ai_proxy(dual x) {
    /* Simple proxy Ai(x) ≈ c0 - c1*x + 0.5*x^2*sin(x) */
    const double c0 = 0.3550280538878172;
    const double c1 = 0.2588194037928068;
    dual term1 = {c0, 0.0};
    dual term2 = { -c1 * x.val, -c1 * x.der };
    dual x2 = dual_mul(x, x);
    dual half = {0.5, 0.0};
    dual term3 = dual_mul(half, dual_mul(x2, dual_sin(x)));
    return dual_add(term1, dual_add(term2, term3));
}

static double airy_ai_prime_dual(double x) {
    dual xd = {x, 1.0};
    dual y = airy_ai_proxy(xd);
    return y.der;
}

int main(void) {
    double acc = 0.0;
    for (int i = 0; i < 1000000; ++i) {
        double x = (i % 1000) * 1e-3;
        acc += airy_ai_prime_dual(x);
    }
    printf("%.13e\n", acc);
    return 0;
}
