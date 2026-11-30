#include "utility/filter.h"
#include "algorithm/spatial_filter.h"
#include "utility/common.h"

using namespace cv;
namespace IPL
{
    cv::Mat FourierFilter::operator()(const cv::Mat& src, const vector<vector<double>>& gauss, int ft_type)
    {
        assert(src.type() == CV_8UC1);

        // FFT
        if (ft_type == 0)
        {

            int  rows     = src.rows;
            int  cols     = src.cols;
            auto src_data = MatToPreCenteredVector2D(src); // MatToVector2D(src); // ImageData(src);

            // 傅里叶变换
            _src_fourier_res = fourier.FFT(src_data);

            // 频率域滤波
            _dst_fourier_res = filter(_src_fourier_res, gauss);

            // 返回空间域
            auto _dst_data = fourier.IFFT(_dst_fourier_res);

            // 输出图像
            auto dst_image_data =
                FreqOffset(Complex2Real(_dst_data, ComplexComponent::Real)); // ConvertToImage(_dst_data);
            auto res = CreateMatU8ByVector2D(dst_image_data);                // Out8UC1(dst_image_data);

            return res;
        }
        // DFT
        else
        {
            int  rows     = src.rows;
            int  cols     = src.cols;
            auto src_data = MatToPreCenteredVector2D(src); // MatToVector2D(src); // ImageData(src);

            // 傅里叶变换
            _src_fourier_res = fourier.DFT(src_data);

            // 频率域滤波
            _dst_fourier_res = filter(_src_fourier_res, gauss);

            // 返回空间域
            auto _dst_data = fourier.IDFT(_dst_fourier_res);

            // 输出图像
            auto dst_image_data =
                FreqOffset(Complex2Real(_dst_data, ComplexComponent::Real)); // ConvertToImage(_dst_data);
            return CreateMatU8ByVector2D(dst_image_data);                    // Out8UC1(dst_image_data);
        }
    }

    cv::Mat ComputeFourierMagnitudeImage(cv::Mat srcImage)
    {
        auto img_vec = IPL::MatToPreCenteredVector2D(srcImage);

        std::vector<std::vector<std::complex<double>>> freq_data;

        if (IsPowerOfTwo(srcImage.rows) && IsPowerOfTwo(srcImage.cols))
            freq_data = IPL::Fourier::FFT(img_vec);
        else
            freq_data = IPL::Fourier::DFT(img_vec);

        auto freq_mag = IPL::Complex2Real(freq_data, IPL::ComplexComponent::LogMagnitude);
        auto freq_img = IPL::CreateMatU8ByVector2D(freq_mag);
        return freq_img;
    }

    vector<vector<std::complex<double>>> FourierFilter::filter(const vector<vector<std::complex<double>>>& freq_image,
                                                               const vector<vector<double>>&               freq_kernel)
    {
        int rows = freq_image.size();
        int cols = freq_image[0].size();

        vector<vector<std::complex<double>>> tmp(rows, vector<std::complex<double>>(cols, 0));

        #pragma omp parallel for
        for (int i = 0; i < rows; i++)
        {
            // #pragma omp parallel for
            for (int j = 0; j < cols; j++)
            {
                tmp[i][j] = freq_kernel[i][j] * freq_image[i][j];
            }
        }

        return tmp;
    }

    cv::Mat BlurArithmetic(const cv::Mat& _src, int kern_size)
    {
        auto src   = IPL::MatToVector2D(_src);
        auto _blur = BlurArithmetic(src, kern_size);
        return CreateMatU8ByVector2D(_blur, true); // NormalizeVec2DToMat(_blur);
    }

    cv::Mat BlurGeometry(const cv::Mat& _src, int kern_size)
    {
        auto src   = IPL::MatToVector2D(_src);
        auto _blur = BlurGeometry(src, kern_size);
        return CreateMatU8ByVector2D(_blur, true);
    }

    cv::Mat BlurHarmonic(const Mat& _src, int kern_size)
    {
        auto src   = IPL::MatToVector2D(_src);
        auto _blur = BlurHarmonic(src, kern_size);
        return CreateMatU8ByVector2D(_blur, true);
    }

    cv::Mat BlurInverseHarmonic(const Mat& _src, int kern_size, double Q)
    {
        auto src   = IPL::MatToVector2D(_src);
        auto _blur = BlurInverseHarmonic(src, kern_size, Q);
        return CreateMatU8ByVector2D(_blur, true);
    }

    cv::Mat BlurMedian(const Mat& _src, int kern_size)
    {
        auto src   = IPL::MatToVector2D(_src);
        auto _blur = BlurMedian(src, kern_size);
        return CreateMatU8ByVector2D(_blur, true);
    }

    cv::Mat BlurMaxMin(const Mat& _src, int kern_size, int type)
    {
        auto src   = IPL::MatToVector2D(_src);
        auto _blur = BlurMaxMin(src, kern_size, type);
        return CreateMatU8ByVector2D(_blur, true);
    }

    cv::Mat BlurMiddle(const Mat& _src, int kern_size /*= 3*/)
    {
        auto src   = IPL::MatToVector2D(_src);
        auto _blur = BlurMiddle(src, kern_size);
        return CreateMatU8ByVector2D(_blur, true);
    }

    cv::Mat BlurModifiedAlpha(const Mat& _src, int kern_size, int d)
    {
        auto src   = IPL::MatToVector2D(_src);
        auto _blur = BlurModifiedAlpha(src, kern_size, d);
        return CreateMatU8ByVector2D(_blur, true);
    }

} // namespace IPL
