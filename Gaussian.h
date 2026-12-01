#pragma once
#include <random>
#include <numbers>
#include <complex>
#include <initializer_list>


template <typename T, int sz>
struct ComplexArray {
    T real[sz], imag[sz];
};

inline std::stringstream content;

template <int n> using ComplexArrayFloat = ComplexArray<float, n>;
using ComplexT = ComplexArrayFloat<1>;

constexpr float pi = std::numbers::pi_v<float>;
constexpr float root2f = std::numbers::sqrt2_v<float>;

constexpr int arrsz(int k, int d) { return 1 << (k * d); }
inline int pow2(int n) { return 1 << n; };

template <typename T>
inline T sqre(T x) { return x * x; };


inline float mag_f(float a, float b) { return std::sqrt(sqre(a) + sqre(b)); }
inline float real(float a, float b) { return a; }
inline float imag(float a, float b) { return b; }
inline float abs_real(float a, float b) { return std::abs(a); }
inline float abs_imag(float a, float b) { return std::abs(b); }
inline float round_imag(float a, float b) { return (float)(int)(50 * b); }
inline float round_real(float a, float b) { return (float)(int)(50 * a); }
inline float hue_func(float a, float b) { return (std::atan2(b, a) + pi) / (2 * pi); }


//float hue_func(float a, float b) { return (std::atan2(b , a) + pi) / (2 * pi); }


template <int sz>
void make_arr(ComplexArrayFloat<sz>* input, float* arr, float (*func)(float, float)) {
    for (int i = 0; i < sz; i++) {
        for (int j = 0; j < sz; j++) {
            arr[i * sz + j] = func(input[i].real[j], input[i].imag[j]);
        }
    }
}

template<typename T>
void write_var_to(T& var, std::stringstream& stream, const char* lst_name) {
    stream << lst_name << " = ";
    stream << var << "\n";
}


inline void write_plain_arr(float* arr, int sz, int stride, std::stringstream& lst_string) {
    lst_string << "[";
    for (int j = 0; j < sz; j++) {
        float lst_val = arr[j * stride];
        lst_string << lst_val;
        if (j != sz - 1) lst_string << ",";
    }
    lst_string << "]\n";
}

inline void write_plain_lst(float* arr, int sz, int stride, std::stringstream& lst_string, const char* lst_name, int k = -1) {
    lst_string << lst_name;
    if (k != -1) lst_string << k;
    lst_string << " = [\n";
    write_plain_arr(arr, sz, stride, lst_string);
}

inline void write_lst_to(float* arr, int sz, int d, int stride, std::stringstream& lst_string, const char* lst_name) {
    lst_string << lst_name;
    lst_string << " = [\n";
    for (int i = 0; i < sz; i++) {
        write_plain_arr(arr + d * i, sz, stride, lst_string);
        if (i != sz - 1) lst_string << ",";
    }
    lst_string << "]\n";
}




template<int N, int n>
struct OmegaTabel {
    inline static float omega[n + n / 4];
    inline static OmegaTabel<N, n / 2> next;

    static float* get_minus_sin() { return (omega + n / 4); }
    static float* get_cos() { return omega; }


    template <typename T>
    static void make_omega_hlpr(T f, float* ome) {

        for (int i = 0; i < n; i++)
            ome[i] = std::cos(2 * pi * i * f / n);

        for (int i = 0; i < n / 4; i++)
            ome[n + i] = omega[i];
    }

    static void make_omega() {
        make_omega_hlpr(1, omega);

        if constexpr (n > 2)
            next.make_omega();
    }
};


template<int N>
struct OmegaTabel<N, 2> {
    inline static float minus_sin[2];
    inline static float cos[2];

    static float* get_minus_sin() { return minus_sin; }
    static float* get_cos() { return cos; }

    static void make_omega() {
        cos[0] = 1;
        cos[1] = -1;
        minus_sin[0] = minus_sin[1] = 0;
    }
};



template<int n>
struct FFTPack : ComplexArrayFloat<n>
{
    static constexpr int nby2 = n / 2;
    static FFTPack<n / 2> even, odd;

    template<int N>
    inline void butterfly(int s, FFTPack<N>& input, int sign) {
        even.butterfly(s, input, sign);
        odd.butterfly(s + (N / n), input, sign);

        float* cos = OmegaTabel<N, n>::get_cos();
        float* minus_sin = OmegaTabel<N, n>::get_minus_sin();

        float fft_div = 1.f;
        if constexpr (n == N) fft_div = N;
        for (int i = 0; i < nby2; i++) {
            float sin = sign * (-minus_sin[i]);
            float odd_real = cos[i] * odd.real[i] + sin * odd.imag[i];
            float odd_imag = cos[i] * odd.imag[i] - sin * odd.real[i];

            this->real[i] = (even.real[i] + odd_real) / fft_div;
            this->imag[i] = (even.imag[i] + odd_imag) / fft_div;
            this->real[i + nby2] = (even.real[i] - odd_real) / fft_div;
            this->imag[i + nby2] = (even.imag[i] - odd_imag) / fft_div;
        }
    }

    template<int N>           
    inline void invrs_fft(FFTPack<N>& input) {
        butterfly(0, input, -1); // -minus_sin = sin
    }

    template<int N>
    inline void fft(FFTPack<N>& input) {
        butterfly(0, input, 1); // minus_sin = -sin
    }
};

template<int n>
FFTPack<n / 2> FFTPack<n>::even;

template<int n>
FFTPack<n / 2> FFTPack<n>::odd;

template<>
struct FFTPack<1> : ComplexArrayFloat<1>
{

    template<int N>
    inline void butterfly(int s, FFTPack<N>& input, int sign) {
        real[0] = input.real[s];
        imag[0] = input.imag[s];
    }

};


struct Indx { int i, j; };

template <int sz>
struct FFT2D {

    static constexpr int sz_sq = sz * sz;
    FFTPack<sz> input[sz], fx[sz], fy[sz];

    FFT2D() {}

    FFTPack<sz>* output() { return &fy[0]; }
    FFTPack<sz>* x_arr() { return &fx[0]; }
    FFTPack<sz>* y_arr() { return &fy[0]; }

    void transpose(ComplexArrayFloat<sz>* arr) {
        for (int i = 0; i < sz; i++) {
            for (int j = i; j < sz; j++) {

                float temp_real = arr[i].real[j];
                arr[i].real[j] = arr[j].real[i];
                arr[j].real[i] = temp_real;

                float temp_imag = arr[i].imag[j];
                arr[i].imag[j] = arr[j].imag[i];
                arr[j].imag[i] = temp_imag;
            }
        }
    }


    void fft_of(FFTPack<sz>(&butrfly_inp)[sz],
        FFTPack<sz>(&butrfly_out)[sz],
        int sign) {
        for (int i = 0; i < sz; i++)
            butrfly_out[i].butterfly(0, butrfly_inp[i], sign);
        transpose(&butrfly_out[0]);
    }

    void make_out_in() {
        memcpy(input, fy, sizeof(input));
    }


    void fft() {
        fft_of(input, fx, 1);
        fft_of(fx, fy, 1);
    }

    void inverse_fft() {
        fft_of(input, fx, -1);
        fft_of(fx, fy, -1);
    }

};

#define DECLARE_CONSTEXPR_GRID_SZ \
constexpr int grid_pow = 6;\
constexpr int grid_sz = 1 << grid_pow;\

DECLARE_CONSTEXPR_GRID_SZ

template <int k>
struct ComplexNoise {
    static constexpr int sz = 1 << k;
    static constexpr int sz_sq = sz * sz;

    //static constexpr float standard = 1 / (root2f * (1 << k / 2));
    //static constexpr float standard = 1 / (2*root2f * (1 << k));
    static constexpr float standard = 1;

    ComplexArrayFloat<sz>* noise;
    float ref_landscp[sz_sq];
    float spectral_bias[sz_sq];
    FFT2D<sz> fft;

    std::random_device seed_gen;
    std::normal_distribution<float> normal{ 0.f, standard };
    std::default_random_engine engine;
    int seed;

    void set_seed(int val) { seed = val; engine.seed(seed); }
    void gen_seed() { set_seed(seed_gen()); }

    void inverse_fft() { fft.inverse_fft(); }

    inline int index(int i, int j) { return i + sz * j; }

    template<typename T>
    void set_vals(T* arr, T val, std::initializer_list<Indx> lst) {
        for (auto& x : lst) arr[index(x.i, x.j)] = val;
    }

    void init_noise() {
        gen_seed();
        int z = sz / 2;
        for (int i = 0; i <= z; i++) {
            for (int j = 0; j <= z; j++) {
                int is = (sz - i) % sz;
                int js = (sz - j) % sz;

                noise[i].real[j] = noise[is].real[js] = normal(engine);
                noise[is].real[j] = noise[i].real[js] = normal(engine);

                float conj1 = normal(engine);
                noise[i].imag[j] = conj1;
                noise[is].imag[js] = -conj1;

                float conj2 = normal(engine);
                noise[is].imag[j] = conj2;
                noise[i].imag[js] = -conj2;
            }
        }

        noise[0].imag[0] = 0;
        noise[0].imag[z] = 0;
        noise[z].imag[z] = 0;
        noise[z].imag[0] = 0;
    }

    void init_spectral_bias() {
        int z = sz / 2;
        for (int i = 0; i < z; i++) {
            for (int j = 0; j < z; j++) {
                int is = (sz - i - 1);
                int js = (sz - j - 1);

                double dis = sqre(z - i - 1) + sqre(z - j - 1);
                double scaled_dis = dis / (double)(z * z);

                constexpr double spec_radii = 0.00005;
                double val = std::pow(1 + std::pow(scaled_dis / spec_radii, 1), -1.5);
                //double val = (i == j == z - 1) ? 1 : 0.1;

                set_vals(spectral_bias, (float)val,
                    { {i,j}, {is,j}, {i,js}, {is,js} });
            }
        }
    }

    void apply_scaling(float* arr) {
        float min, max;
        max = min = arr[0];
        for (int i = 0; i < sz_sq; i++) {
            float val = arr[i];
            if (max < val) max = val;
            if (min > val) min = val;
        }
        std::cout << "max: " << max << "   min: " << min << "\n";
        for (int i = 0; i < sz_sq; i++) arr[i] = (arr[i] - min) / (max - min);
    }

    void apply_spectral_bias() {
        for (int i = 0; i < sz; i++) {
            for (int j = 0; j < sz; j++) {
                noise[i].real[j] *= spectral_bias[index(i, j)];
                noise[i].imag[j] *= spectral_bias[index(i, j)];
            }
        }
    }

    void set_imag_zero() {
        for (int i = 0; i < sz; i++) {
            for (int j = 0; j < sz; j++) {
                noise[i].imag[j] = 0;
            }
        }
    }

    void colored_noise(float* hue, float* inten) {
        make_arr(noise, hue, hue_func);
        make_arr(noise, inten, mag_f);
        apply_scaling(inten);
    }

    void grayscale_noise(float* mag_arr) {
        make_arr(noise, mag_arr, abs_real);
        apply_scaling(mag_arr);
    }

    void output_grayscale(float* mag_arr) {
        make_arr(fft.y_arr(), mag_arr, real);

        for (int i = 0; i < sz; i++) {
            for (int j = 0; j < sz; j++) {
                mag_arr[i + sz * j] *= (1 - 2 * ((i + j) % 2 == 0));

            }
        }
        
        apply_scaling(mag_arr);
    }

    void output_colored(float* hue, float* inten) {
        make_arr(&(fft.y_arr())[0], inten, abs_real);
        make_arr(&(fft.y_arr())[0], hue, hue_func);
        apply_scaling(inten);
    }

    void make_new_field() {
        init_noise();
        apply_spectral_bias();
        fft.inverse_fft();
    }

    ComplexNoise() {
        OmegaTabel<sz, sz>::make_omega();
        noise = fft.input;
        //init_noise();
        init_spectral_bias();
    }
};




template<int n>
struct Gradient {

    glm::vec3 gradient;
    float omega[n + n / 4];
    ComplexArrayFloat<n> buffer_pack;

    float* get_minus_sin() { return (omega + n / 4); }
    float* get_cos() { return omega; }


    void init_sin_cos(float f) {
        OmegaTabel<n, n>::make_omega_hlpr(f, omega);
    }

    void gradient_sum(int dst_indx, ComplexArrayFloat<n>& forier_space, bool derivatv_sum) {

        float* cos = get_cos();
        float* minus_sin = get_minus_sin();
        float real = 0, imag = 0;

        for (int i = 0; i < n; i++) {
            int factr = (derivatv_sum) ? i : 1;
            float sin = -minus_sin[i];
            real += cos[i] * forier_space.real[i] - sin * forier_space.imag[i];
            imag += cos[i] * forier_space.imag[i] + sin * forier_space.real[i];
        }

        buffer_pack.real[dst_indx] = real;
        buffer_pack.imag[dst_indx] = imag;

    }

    void calc_gradient_hlpr(ComplexArrayFloat<n>* pack, bool xy_indx) {
        for (int i = 0; i < n; i++) gradient_sum(i, pack[i], xy_indx);
        gradient_sum(0, buffer_pack, !xy_indx);
        gradient[xy_indx] = length(glm::vec2(buffer_pack.real[0], buffer_pack.imag[0]));
    }

    glm::vec3 calc_gradeint(ComplexArrayFloat<n>* pack, glm::vec3 fxy) {

        init_sin_cos(fxy.x);
        calc_gradient_hlpr(pack, 0);
        init_sin_cos(fxy.z);
        calc_gradient_hlpr(pack, 1);

        return gradient;
    }
};


