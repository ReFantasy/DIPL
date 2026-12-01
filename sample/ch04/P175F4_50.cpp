#include "dipl.h"
#include "utility/reflection.h"
#include <vector>
using namespace cv;

using namespace std;

namespace
{

    Mat GLPFExampel(const Mat& src, double D0)
    {
        assert(src.type() == CV_8UC1);

        // 初始化变量和数据
        IPL::FourierFilter fourier_filter;

        // Mat src_fft;
        // src.copyTo(src_fft);
        // int old_rows = src_fft.rows;
        // int old_cols = src_fft.cols;

        // // 寻找最佳图像尺寸
        // int optimal_rows = IPL::NearestPowerOfTwo(src_fft.rows);
        // int optimal_cols = IPL::NearestPowerOfTwo(src_fft.cols);

        // resize(src_fft, src_fft, {optimal_cols, optimal_rows});

        // // 生成滤波核
        // auto kernel_fft = IPL::GLPF(src_fft.rows, src_fft.cols, D0);

        // Mat dst = fourier_filter(src_fft, kernel_fft);

        // resize(dst, dst, {old_cols, old_rows});
        // return dst;

        Mat resized;
        // resize(src, resized, Size(1024 + 1, 1024));
        resized = src.clone();

        // resized.clone().copyTo(src_fft);
        // std::cout << "src size:" << resized.rows << ", " << resized.cols << std::endl;
        int old_rows     = resized.rows;
        int old_cols     = resized.cols;
        int optimal_rows = old_rows * 2;
        int optimal_cols = old_cols * 2;

        int  pad_row      = optimal_rows - resized.rows;
        int  pad_col      = optimal_cols - resized.cols;
        auto padded_image = IPL::PaddingImage(IPL::MatToVector2D(resized), 0, pad_col, 0, pad_row);
        auto kernel_fft   = IPL::GLPF(optimal_rows, optimal_cols, D0);

        cv::Mat resized_image(optimal_rows, optimal_cols, CV_8UC1);
#pragma omp parallel for
        for (int i = 0; i < optimal_rows; i++)
        {
#pragma omp parallel for
            for (int j = 0; j < optimal_cols; j++)
            {
                resized_image.data[i * optimal_cols + j] = (uchar)padded_image[i][j];
            }
        }

        Timer timer;
        timer.Start();
        Mat dst = fourier_filter(resized_image, kernel_fft);
        std::cout << "fft time: " << timer.Elapse() << " milliseconds" << std::endl;

        cv::Rect rect(0, 0, resized.cols, resized.rows);
        return dst(rect);
    }

    int P175F4_50()
    {
        std::string image_path = std::string(DATA_DIR) + "/DIP3E_Original_Images_CH04/Fig0450(a)(woman_original).tif";
        Mat         src        = imread(image_path, 0);

        auto b = GLPFExampel(src, 100);
        auto c = GLPFExampel(src, 80);

        imshow("a", src);
        imshow("b", b);
        imshow("c", c);

        waitKey();
        return 0;
    }

    REGISTER_FUNC("P175F4_50", P175F4_50);

} // namespace
