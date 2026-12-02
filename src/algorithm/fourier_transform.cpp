#include "algorithm/fourier_transform.h"
#include "utility/Timer.h"
#include <bit>
#include <cassert>
#include <complex>
#include <iostream>
using std::complex;
using std::vector;
namespace IPL
{

    Fourier::Fourier() {}

    Fourier::~Fourier() {}

    std::vector<std::complex<double>> Fourier::DFT(const std::vector<double>& data)
    {
        //         if (M <= 0)
        //             M = data.size();

        //         // std::vector<std::complex<double>> res;
        //         // for (int i = 0; i < data.size(); i++)
        //         //     res.push_back(std::complex<double>(data[i], 0));

        //         std::vector<std::complex<double>> res(data.size());
        // #pragma omp parallel for
        //         for (int i = 0; i < data.size(); i++)
        //             res[i] = std::complex<double>(data[i], 0);

        //         return DFT(res, M);

        auto complex_vec = IPL::MapVector(data, [](const double& value) { return std::complex<double>(value, 0.0); });

        return DFT(complex_vec);
    }

    vector<complex<double>> Fourier::DFT(const vector<complex<double>>& data)
    {
        /////////////////////////////////////////////////////////////
        // 原始版本
        /////////////////////////////////////////////////////////////
        //         int N = data.size();
        //         if (M <= 0)
        //             M = N;
        //         auto out = std::vector<std::complex<double>>(M, std::complex<double>(0.0, 0.0));
        // #pragma omp parallel for
        //         for (int m = 0; m < M; m++)
        //         {
        //             std::complex<double> tmp {0.0, 0.0};
        //             for (int n = 0; n < N; n++)
        //             {
        //                 tmp += (data[n] * EulerTransform((-2.0 * PI * m * n) / M).NativeComplex());
        //             }
        //             out[m] = tmp;
        //         }
        //         return out;

        /////////////////////////////////////////////////////////////
        // 原始版本--优化版本
        /////////////////////////////////////////////////////////////
        //         const int N = static_cast<int>(data.size());
        //         if (M <= 0)
        //             M = N;
        //         vector<complex<double>> out(M);
        //         const double            angle_step = -2.0 * PI / M;
        // #pragma omp parallel for schedule(static)
        //         for (int m = 0; m < M; ++m)
        //         {
        //             const double          angle = angle_step * m;
        //             const complex<double> step {std::cos(angle), std::sin(angle)};
        //             complex<double> sum {0.0, 0.0};
        //             complex<double> twiddle {1.0, 0.0};
        //             for (int n = 0; n < N; ++n)
        //             {
        //                 sum += data[n] * twiddle;
        //                 twiddle *= step;
        //             }
        //             out[m] = sum;
        //         }
        //         return out;

        //////////////////////////////////////////////////////////////
        // Bluestein's algorithm
        //////////////////////////////////////////////////////////////
        auto BluesteinFFT = [](const std::vector<std::complex<double>>& f) -> std::vector<std::complex<double>> {
            size_t N = f.size();

            if (N == 0)
                return {};

            if (N == 1)
                return f;

            // 如果 N 本身就是 2 的整数次幂
            // 则直接使用基 2 FFT
            if ((N & (N - 1)) == 0)
                return FFT(f);

            // 寻找满足 M >= 2N-1 的最小 2 的整数次幂
            size_t M = 1;

            while (M < 2 * N - 1)
                M *= 2;

            std::vector<std::complex<double>> a(M, 0);
            std::vector<std::complex<double>> b(M, 0);

            // 构造序列 a 和 b
            for (size_t n = 0; n < N; n++)
            {
                double theta = PI * double(n) * double(n) / N;

                std::complex<double> w(cos(theta), sin(theta));

                a[n] = f[n] * conj(w);
                b[n] = w;

                if (n != 0)
                    b[M - n] = w;
            }

            // 分别进行 M 点 FFT
            std::vector<std::complex<double>> A = FFT(a);
            std::vector<std::complex<double>> B = FFT(b);

            // 频率域逐元素相乘
            for (size_t k = 0; k < M; k++)
                A[k] *= B[k];

            // 逆变换，得到卷积结果
            std::vector<std::complex<double>> c = IFFT(A);

            // 构造最终的 N 点 DFT 结果
            std::vector<std::complex<double>> F(N);

            for (size_t k = 0; k < N; k++)
            {
                double theta = -PI * double(k) * double(k) / N;

                std::complex<double> w(cos(theta), sin(theta));

                F[k] = c[k] * w;
            }

            return F;
        };

        return BluesteinFFT(data);
    }

    vector<complex<double>> Fourier::IDFT(const std::vector<std::complex<double>>& freq_data)
    {
        int M = freq_data.size();

        vector<complex<double>> array_in_conjugate = freq_data;
#pragma omp parallel for
        for (auto& e : array_in_conjugate)
            e = std::conj(e);

        auto f = DFT(array_in_conjugate);

#pragma omp parallel for
        for (auto& e : f)
            e *= 1.0 / M;

#pragma omp parallel for
        for (auto& e : f)
            e = std::conj(e);

        return f;

        //         int M = freq_data.size();
        //         if (N <= 0)
        //             N = M;

        //         std::vector<std::complex<double>> time_space_data(N);

        // #pragma omp parallel for
        //         for (int n = 0; n < N; n++)
        //         {
        //             std::complex<double> tmp {0.0, 0.0};
        //             for (int m = 0; m < M; m++)
        //             {
        //                 tmp += (freq_data[m] * EulerTransform((2.0 * PI * m * n) / M).NativeComplex());
        //             }
        //             time_space_data[n] = tmp * (1.0 / M);
        //         }

        //         return time_space_data;

        //         const int M = static_cast<int>(freq_data.size());

        //         if (M == 0)
        //             return {};

        //         if (N <= 0)
        //             N = M;

        //         std::vector<std::complex<double>> result(N);

        // #pragma omp parallel for schedule(static)
        //         for (int n = 0; n < N; ++n)
        //         {
        //             const double               angle = 2.0 * PI * n / M;
        //             const std::complex<double> step  = {std::cos(angle), std::sin(angle)};

        //             std::complex<double> sum {0.0, 0.0};
        //             std::complex<double> twiddle {1.0, 0.0};

        //             for (int m = 0; m < M; ++m)
        //             {
        //                 sum += freq_data[m] * twiddle;
        //                 twiddle *= step;
        //             }
        //             result[n] = sum / static_cast<double>(M);
        //         }

        //         return result;
    }

    vector<vector<complex<double>>> Fourier::DFT(const vector<vector<double>>& array_in)
    {
        assert(array_in.size() > 0);
        assert(array_in[0].size() > 0);

        int M = array_in.size();
        int N = array_in[0].size();

        // std::vector<std::vector<std::complex<double>>> tmp(
        //     array_in.size(), std::vector<std::complex<double>>(array_in[0].size(), {0, 0}));
        // for (int i = 0; i < M; i++)
        // {
        //     for (int j = 0; j < N; j++)
        //     {
        //         tmp[i][j] = {array_in[i][j], 0};
        //     }
        // }
        vector<vector<complex<double>>> tmp(array_in.size());

#pragma omp parallel for
        for (int i = 0; i < static_cast<int>(array_in.size()); ++i)
        {
            const auto& row         = array_in[i];
            auto&       complex_row = tmp[i];
            complex_row.reserve(row.size());

            for (double value : row)
            {
                complex_row.emplace_back(value, 0.0);
            }
        }

        return DFT(tmp);
    }
    vector<vector<complex<double>>> Fourier::DFT(const vector<vector<complex<double>>>& array_in)
    {

        /*    严格按照傅里叶变换公式计算
         *
         * assert(array_in.size() > 0);
         * assert(array_in[0].size() > 0);
         *
         * int M = array_in.size();
         * int N = array_in[0].size();
         *
         * vector<vector<complex<double>>> array_out(M, vector<complex<double>>(N, 0));
         *
         * for (int u = 0; u < M; u++)
         * {
         *	 for (int v = 0; v < N; v++)
         *	 {
         *		 std::complex<double> tmp(0, 0);
         *
         *		 for (int x = 0; x < M; x++)
         *		 {
         *	 		 for (int y = 0; y < N; y++)
         *			 {
         *				 Eulerform el(1, -2.0*PI*(u*x / (double)M + v * y / (double)N));
         *				 tmp += (array_in[x][y] * el.GetComplex());
         *			 }
         *		 }
         *		 array_out[u][v] = tmp;
         *	 }
         * }
         *
         * return array_out;
         */

        /*
         *
         *  离散傅里叶变换的优化版本 公式：数字图像处理第三版 P187
         *
         */

        assert(array_in.size() > 0);
        assert(array_in[0].size() > 0);

        int M = array_in.size();
        int N = array_in[0].size();

        vector<vector<complex<double>>> array_out(M);

// 先进行行变换
#pragma omp parallel for
        for (int i = 0; i < M; i++)
        {
            array_out[i] = DFT(array_in[i]);
        }

        // 再进行列变换
        vector<vector<complex<double>>> buffer(N, vector<complex<double>>(M, {0, 0}));
#pragma omp parallel for
        for (int j = 0; j < N; j++)
        {
            auto& tmp = buffer[j];
            for (int k = 0; k < M; k++)
            {
                tmp[k] = array_out[k][j];
            }

            auto dft_col = DFT(tmp);

            for (int k = 0; k < M; k++)
            {
                array_out[k][j] = dft_col[k];
            }
        }
        return array_out;
    }

    vector<vector<complex<double>>> Fourier::IDFT(const vector<vector<complex<double>>>& array_in)
    {

        // 原始版本
        // assert(array_in.size() > 0);
        // assert(array_in[0].size() > 0);
        //
        // int M = array_in.size();
        // int N = array_in[0].size();
        //
        //
        // vector<vector<complex<double>>> array_out_com(M, vector<complex<double>>(N,
        // complex<double>()));
        //
        // for (int x = 0; x < M; x++)
        // {
        //     for (int y = 0; y < N; y++)
        //     {
        //         complex<double> tmp;
        //
        //         for (int u = 0; u < M; u++)
        //         {
        //             for (int v = 0; v < N; v++)
        //             {
        //                 EulerTransform el(1, 2.0*PI*(u*x / (double)M + v * y / (double)N));
        //                 tmp += (array_in[u][v] * el.NativeComplex());
        //             }
        //         }
        //
        //         array_out_com[x][y] = { tmp.real() / M / N, tmp.imag() / M / N };
        //
        //     }
        // }
        //
        // return array_out_com;

        /*
         *
         *  离散傅里叶逆变换的优化版本 公式：数字图像处理第三版 P187
         *
         */
        int  M = array_in.size();
        int  N = array_in[0].size();
        auto f = array_in;
        for (int i = 0; i < M; i++)
        {
            for (int j = 0; j < N; j++)
            {
                f[i][j] = std::conj(f[i][j]);
            }
        }

        f = DFT(f);
        for (int i = 0; i < M; i++)
        {
            for (int j = 0; j < N; j++)
            {
                f[i][j] = std::conj(f[i][j]) * (1.0 / (M * N));
            }
        }
        return f;
    }

    bool IsPowerOfTwo(int n)
    {
        // std::has_single_bit(1) 也为 true，而这里要求 k 从 1 起算，故排除 n <= 1
        return n > 1 && std::has_single_bit(static_cast<unsigned>(n));
    }

    int NearestPowerOfTwo(int n)
    {
        if (n <= 2)
            return 2;

        const unsigned u = static_cast<unsigned>(n);
        if (u > (1u << 30)) // int 能表示的最大 2 的幂就是 2^30
            return 1 << 30;

        const unsigned lo = std::bit_floor(u); // 最大的 2^k <= u
        const unsigned hi = std::bit_ceil(u);  // 最小的 2^k >= u（u 本身是 2 的幂时二者相等）
        return static_cast<int>(u - lo <= hi - u ? lo : hi);
    }

    std::pair<int, int> GetOptimalFFTSize(int rows, int cols)
    {
        int opt_rows = 2;
        int opt_cols = 2;

        while (opt_rows < rows || opt_cols < cols)
        {
            if (opt_rows < rows)
                opt_rows *= 2;
            if (opt_cols < cols)
                opt_cols *= 2;
        }
        return {opt_rows, opt_cols};
    }

    EulerTransform::EulerTransform(double theta) { _complex = std::complex<double>(cos(theta), sin(theta)); }

    EulerTransform::EulerTransform(double magnitude, double theta)
    {
        // double re = magnitude * cos(theta);
        // double im = magnitude * sin(theta);
        // _complex  = std::complex<double>(re, im);
        assert(std::complex<double>(magnitude * cos(theta), magnitude * sin(theta)) == std::polar(magnitude, theta));
        _complex = std::polar(magnitude, theta);
    }

    double EulerTransform::Magnitude() const { return std::abs(_complex); }

    double EulerTransform::Theta() const { return std::arg(_complex); }

    const std::complex<double>& EulerTransform::NativeComplex() const { return _complex; }

    /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    vector<complex<double>> Fourier::FFT(const vector<double>& data)
    {
        auto complex_vec = IPL::MapVector(data, [](const double& value) { return std::complex<double>(value, 0.0); });
        return FFT(complex_vec);
    }

    vector<complex<double>> Fourier::FFT(const vector<complex<double>>& in)
    {
        assert(IsPowerOfTwo(in.size()));

        std::vector<std::complex<double>> out(in.size());

        int K = in.size() / 2;

        if (K > 1)
        {
            std::vector<std::complex<double>> even(K);
            std::vector<std::complex<double>> odd(K);
            for (int i = 0; i < in.size(); i += 2)
            {
                even[i / 2] = in[i];
                odd[i / 2]  = in[i + 1];
            }

            auto even_fourier = FFT(even);
            auto odd_fourier  = FFT(odd);

            std::vector<std::complex<double>> W_2k_u(K);
            for (int i = 0; i < K; i++)
            {
                W_2k_u[i] = odd_fourier[i] * IPL::EulerTransform(-2.0 * PI * i / 2 / K).NativeComplex();
            }

            for (int i = 0; i < K; i++)
            {
                out[i] = even_fourier[i] + W_2k_u[i];
            }
            for (int i = 0; i < K; i++)
            {
                out[i + K] = even_fourier[i] - W_2k_u[i];
            }
        }
        else
        {
            assert(K == 1);
            std::complex<double> even0 = in[0];
            std::complex<double> odd0  = in[1];
            out[0]                     = even0 + odd0;
            out[1]                     = even0 - odd0;
        }

        return out;
    }

    /*
     *  We use FFT to compute IFFT.
     *  To get f(x,y), we just need to input F*(u,v), which is the complex conjugate of the
     * F(u,v), to FFT, and the return of FFT is the value MNf*(x,y). Once we can know
     * MNf*(x,y), we can get f(x,y) easily.
     */
    vector<complex<double>> Fourier::IFFT(const vector<complex<double>>& array_in)
    {
        int M = array_in.size();

        vector<complex<double>> array_in_conjugate = array_in;
#pragma omp parallel for
        for (auto& e : array_in_conjugate)
            e = std::conj(e);

        auto f = FFT(array_in_conjugate);

#pragma omp parallel for
        for (auto& e : f)
            e *= 1.0 / M;

#pragma omp parallel for
        for (auto& e : f)
            e = std::conj(e);

        return f;
    }

    vector<vector<complex<double>>> Fourier::FFT(const vector<vector<double>>& array_in)
    {
        auto complex_array = IPL::MapVector(array_in, [](const std::vector<double>& row) {
            return IPL::MapVector(row, [](double value) { return std::complex<double>(value, 0.0); });
        });
        return FFT(complex_array);
    }

    vector<vector<complex<double>>> Fourier::FFT(const vector<vector<complex<double>>>& array_in)
    {
        assert(array_in.size() > 0);
        assert(array_in[0].size() > 0);

        int M = array_in.size();
        int N = array_in[0].size();

        vector<vector<complex<double>>> array_out;

        // 先进行行变换
        for (int i = 0; i < M; i++)
        {
            array_out.push_back(FFT(array_in[i]));
        }

        // 再进行列变换
        vector<complex<double>> tmp(M, {0, 0});
        for (int j = 0; j < N; j++)
        {
            for (int k = 0; k < M; k++)
            {
                tmp[k] = array_out[k][j];
            }
            auto dft_col = std::move(FFT(tmp));

            for (int k = 0; k < M; k++)
            {
                array_out[k][j] = dft_col[k];
            }
        }
        return array_out;
    }

    vector<vector<complex<double>>> Fourier::IFFT(const vector<vector<complex<double>>>& array_in)
    {
        int M = array_in.size();
        int N = array_in[0].size();

        auto f = array_in;

        for (auto& e : f)
            for (auto& h : e)
                h = std::conj(h);

        f = FFT(f);

        for (auto& e : f)
            for (auto& h : e)
                h *= (1.0 / (M * N));

        for (auto& e : f)
            for (auto& h : e)
                h = std::conj(h);

        return f;

        // assert(array_in.size() > 0);
        // assert(array_in[0].size() > 0);
        //
        // int M = array_in.size();
        // int N = array_in[0].size();
        //
        // vector<vector<complex<double>>> array_out;
        //
        // // 先进行行变换
        // for (int i = 0; i < M; i++)
        // {
        //     array_out.push_back(std::move(IFFT(array_in[i])));
        // }
        //
        // // 再进行列变换
        // vector<complex<double>> tmp(M, {0, 0});
        // for (int j = 0; j < N; j++)
        // {
        //     for (int k = 0; k < M; k++)
        //     {
        //         tmp[k] = array_out[k][j];
        //     }
        //     auto dft_col = std::move(IFFT(tmp));
        //
        //     for (int k = 0; k < M; k++)
        //     {
        //         array_out[k][j] = dft_col[k];
        //     }
        // }
        // return array_out;
    }

} // namespace IPL
