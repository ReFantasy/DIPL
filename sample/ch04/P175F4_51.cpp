#include "dipl.h"
#include "utility/reflection.h"
#include <vector>

using namespace cv;

using namespace std;
Mat GLPFExampel(const Mat& src, double D0)
{
    assert(src.type() == CV_8UC1);

    // 初始化变量和数据
    IPL::FourierFilter fourier_filter;

    Mat src_fft;
    src.copyTo(src_fft);
    int old_rows = src_fft.rows;
    int old_cols = src_fft.cols;

    // 寻找最佳图像尺寸
    int optimal_rows = old_rows * 2;
    int optimal_cols = old_cols * 2;
    
    auto padded_image = IPL::PaddingImage(IPL::MatToVector2D(src_fft), 0, old_cols,0, old_rows);
    
    // 生成滤波核
    auto kernel_fft = IPL::GLPF(optimal_rows, optimal_cols, D0);

    Mat dst = fourier_filter(IPL::Vector2DToMat(padded_image), kernel_fft);

    cv::Rect rect(0, 0, src.cols, src.rows);
    return dst(rect);
}

int P175F4_51()
{
    std::string image_path = std::string(DATA_DIR) + "/DIP3E_Original_Images_CH04/Fig0451(a)(satellite_original).tif";
    Mat         src        = imread(image_path, 0);

    auto b = GLPFExampel(src, 50);
    auto c = GLPFExampel(src, 20);

    imshow("a", src);
    imshow("b", b);
    imshow("c", c);

    waitKey();
    return 0;
}
REGISTER_FUNC("P175F4_51", P175F4_51);
