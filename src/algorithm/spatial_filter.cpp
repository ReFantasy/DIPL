// #include "spatial_filter.h"
// #include "frequency_filter.h"
// #include "dipl.h"
#include "algorithm/spatial_filter.h"
#include "algorithm/frequency_filter.h"
#include "algorithm/wavelet_transform.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <numeric>

std::vector<std::vector<double>>
IPL::PaddingImage(const std::vector<std::vector<double>>& src, int left, int right, int top, int bottom)
{
    assert(!src.empty() && !src[0].empty());
    assert(left >= 0 && right >= 0 && top >= 0 && bottom >= 0);

    const int old_rows = static_cast<int>(src.size());
    const int old_cols = static_cast<int>(src[0].size());

#ifndef NDEBUG
    // The implementation relies on a rectangular image.
    for (const auto& row : src)
        assert(static_cast<int>(row.size()) == old_cols);
#endif

    // Nothing to pad: avoid a pointless deep copy.
    if (left == 0 && right == 0 && top == 0 && bottom == 0)
        return src;

    const int new_rows = old_rows + top + bottom;
    const int new_cols = old_cols + left + right;

    std::vector<std::vector<double>> new_image(new_rows, std::vector<double>(new_cols, 0.0));

    // Step 1: move the original image to the centre of the canvas.
    for (int i = 0; i < old_rows; ++i)
    {
        std::copy_n(src[i].begin(), old_cols, new_image[i + top].begin() + left);
    }

    // Step 2: replicate the leftmost / rightmost column of every row.
    for (int i = 0; i < old_rows; ++i)
    {
        auto& dst_row = new_image[i + top];
        std::fill_n(dst_row.begin(), left, src[i][0]);
        std::fill_n(dst_row.begin() + left + old_cols, right, src[i][old_cols - 1]);
    }

    // Step 3: replicate the first / last row. Every row is complete at this
    // point (including the four corners), so a whole-row copy is both correct
    // and cache friendly.
    // NOTE: the last source row of the original image lives at index
    //       top + old_rows - 1 in the padded image, not old_rows - 1.
    // Both references never alias the rows being written below, and no
    // reallocation can happen because the sizes already match.
    const auto& first_row = new_image[top];
    const auto& last_row  = new_image[top + old_rows - 1];

    for (int i = 0; i < top; ++i)
        new_image[i] = first_row;

    for (int i = 0; i < bottom; ++i)
        new_image[top + old_rows + i] = last_row;

    return new_image;
}

std::vector<std::vector<double>> IPL::PaddingImage(const std::vector<std::vector<double>>& src, int n)
{
    return PaddingImage(src, n, n, n, n);
}

std::vector<std::vector<double>> IPL::BlurArithmetic(const std::vector<std::vector<double>>& src, int kern_size)
{
    // �ж��˲��˴�С�Ƿ�Ϊ����
    if (!IsOdd(kern_size))
        kern_size += 1;

    // ��չͼ��߽�
    int  half_kern    = (kern_size - 1) / 2;
    auto image_padded = PaddingImage(src, half_kern);

    // ��ֵ�˲�
    int                              rows = src.size();
    int                              cols = src[0].size();
    std::vector<std::vector<double>> dst(rows, std::vector<double>(cols, 0.0));

    for (int i = half_kern; i < rows + half_kern; i++)
    {
        for (int j = half_kern; j < cols + half_kern; j++)
        {
            double tmp = 0;
            for (int m = i - half_kern; m <= i + half_kern; m++)
            {
                for (int n = j - half_kern; n <= j + half_kern; n++)
                {
                    tmp += image_padded[m][n];
                }
            }

            tmp /= (kern_size * kern_size);
            dst[i - half_kern][j - half_kern] = tmp;
        }
    }
    return dst;
}

std::vector<std::vector<double>> IPL::BlurGeometry(const std::vector<std::vector<double>>& src, int kern_size)
{
    // �ж��˲��˴�С�Ƿ�Ϊ����
    if (!IsOdd(kern_size))
        kern_size += 1;

    // ��չͼ��߽�
    int  half_kern    = (kern_size - 1) / 2;
    auto image_padded = PaddingImage(src, half_kern);

    // ��ֵ�˲�
    int                              rows = src.size();
    int                              cols = src[0].size();
    std::vector<std::vector<double>> dst(rows, std::vector<double>(cols, 0.0));

    for (int i = half_kern; i < rows + half_kern; i++)
    {
        for (int j = half_kern; j < cols + half_kern; j++)
        {
            double tmp = 1;
            for (int m = i - half_kern; m <= i + half_kern; m++)
            {
                for (int n = j - half_kern; n <= j + half_kern; n++)
                {
                    if (image_padded[m][n] != 0)
                        tmp *= image_padded[m][n];
                }
            }

            dst[i - half_kern][j - half_kern] = std::pow(tmp, 1.0 / (kern_size * kern_size));
        }
    }
    return dst;
}

std::vector<std::vector<double>> IPL::BlurHarmonic(const std::vector<std::vector<double>>& src, int kern_size)
{
    // �ж��˲��˴�С�Ƿ�Ϊ����
    if (!IsOdd(kern_size))
        kern_size += 1;

    // ��չͼ��߽�
    int  half_kern    = (kern_size - 1) / 2;
    auto image_padded = PaddingImage(src, half_kern);

    // ��ֵ�˲�
    int                              rows = src.size();
    int                              cols = src[0].size();
    std::vector<std::vector<double>> dst(rows, std::vector<double>(cols, 0.0));

    for (int i = half_kern; i < rows + half_kern; i++)
    {
        for (int j = half_kern; j < cols + half_kern; j++)
        {
            double tmp = 0;
            for (int m = i - half_kern; m <= i + half_kern; m++)
            {
                for (int n = j - half_kern; n <= j + half_kern; n++)
                {
                    tmp += 1.0 / image_padded[m][n];
                }
            }

            tmp                               = kern_size * kern_size / tmp;
            dst[i - half_kern][j - half_kern] = tmp;
        }
    }
    return dst;
}

std::vector<std::vector<double>>
IPL::BlurInverseHarmonic(const std::vector<std::vector<double>>& src, int kern_size, double Q)
{
    // �ж��˲��˴�С�Ƿ�Ϊ����
    if (!IsOdd(kern_size))
        kern_size += 1;

    // ��չͼ��߽�
    int  half_kern    = (kern_size - 1) / 2;
    auto image_padded = PaddingImage(src, half_kern);

    // ��ֵ�˲�
    int                              rows = src.size();
    int                              cols = src[0].size();
    std::vector<std::vector<double>> dst(rows, std::vector<double>(cols, 0.0));

    for (int i = half_kern; i < rows + half_kern; i++)
    {
        for (int j = half_kern; j < cols + half_kern; j++)
        {
            double tmp1 = 0;
            double tmp2 = 0;
            for (int m = i - half_kern; m <= i + half_kern; m++)
            {
                for (int n = j - half_kern; n <= j + half_kern; n++)
                {
                    tmp1 += std::pow(image_padded[m][n], Q + 1);
                    tmp2 += std::pow(image_padded[m][n], Q);
                }
            }

            dst[i - half_kern][j - half_kern] = tmp1 / tmp2;
        }
    }
    return dst;
}

std::vector<std::vector<double>> IPL::BlurMedian(const std::vector<std::vector<double>>& src, int kern_size)
{
    // �ж��˲��˴�С�Ƿ�Ϊ����
    if (!IsOdd(kern_size))
        kern_size += 1;

    // ��չͼ��߽�
    int  half_kern    = (kern_size - 1) / 2;
    auto image_padded = PaddingImage(src, half_kern);

    // ��ֵ�˲�
    int                              rows = src.size();
    int                              cols = src[0].size();
    std::vector<std::vector<double>> dst(rows, std::vector<double>(cols, 0.0));

    for (int i = half_kern; i < rows + half_kern; i++)
    {
        for (int j = half_kern; j < cols + half_kern; j++)
        {
            std::vector<double> tmps;
            for (int m = i - half_kern; m <= i + half_kern; m++)
            {
                for (int n = j - half_kern; n <= j + half_kern; n++)
                {
                    tmps.push_back(image_padded[m][n]);
                }
            }

            std::sort(tmps.begin(), tmps.end());
            dst[i - half_kern][j - half_kern] = tmps[tmps.size() / 2];
        }
    }
    return dst;
}

std::vector<std::vector<double>> IPL::BlurMaxMin(const std::vector<std::vector<double>>& src, int kern_size, int type)
{
    // �ж��˲��˴�С�Ƿ�Ϊ����
    if (!IsOdd(kern_size))
        kern_size += 1;

    // ��չͼ��߽�
    int  half_kern    = (kern_size - 1) / 2;
    auto image_padded = PaddingImage(src, half_kern);

    // ��ֵ�˲�
    int                              rows = src.size();
    int                              cols = src[0].size();
    std::vector<std::vector<double>> dst(rows, std::vector<double>(cols, 0.0));

    for (int i = half_kern; i < rows + half_kern; i++)
    {
        for (int j = half_kern; j < cols + half_kern; j++)
        {
            std::vector<double> tmps;
            for (int m = i - half_kern; m <= i + half_kern; m++)
            {
                for (int n = j - half_kern; n <= j + half_kern; n++)
                {
                    tmps.push_back(image_padded[m][n]);
                }
            }

            if (type == 0)
                dst[i - half_kern][j - half_kern] = *(std::min_element(tmps.begin(), tmps.end()));
            else
                dst[i - half_kern][j - half_kern] = *(std::max_element(tmps.begin(), tmps.end()));
        }
    }
    return dst;
}

std::vector<std::vector<double>> IPL::BlurMiddle(const std::vector<std::vector<double>>& src, int kern_size)
{
    // �ж��˲��˴�С�Ƿ�Ϊ����
    if (!IsOdd(kern_size))
        kern_size += 1;

    // ��չͼ��߽�
    int  half_kern    = (kern_size - 1) / 2;
    auto image_padded = PaddingImage(src, half_kern);

    // ��ֵ�˲�
    int                              rows = src.size();
    int                              cols = src[0].size();
    std::vector<std::vector<double>> dst(rows, std::vector<double>(cols, 0.0));

    for (int i = half_kern; i < rows + half_kern; i++)
    {
        for (int j = half_kern; j < cols + half_kern; j++)
        {
            std::vector<double> tmps;
            for (int m = i - half_kern; m <= i + half_kern; m++)
            {
                for (int n = j - half_kern; n <= j + half_kern; n++)
                {
                    tmps.push_back(image_padded[m][n]);
                }
            }

            double minv                       = *(std::min_element(tmps.begin(), tmps.end()));
            double maxv                       = *(std::max_element(tmps.begin(), tmps.end()));
            dst[i - half_kern][j - half_kern] = (minv + maxv) / 2;
        }
    }
    return dst;
}

std::vector<std::vector<double>>
IPL::BlurModifiedAlpha(const std::vector<std::vector<double>>& src, int kern_size, int d)
{
    // �ж��˲��˴�С�Ƿ�Ϊ����
    if (!IsOdd(kern_size))
        kern_size += 1;
    if (d >= kern_size * kern_size)
        d = kern_size * kern_size - 1;

    // ��չͼ��߽�
    int  half_kern    = (kern_size - 1) / 2;
    auto image_padded = PaddingImage(src, half_kern);

    // ��ֵ�˲�
    int                              rows = src.size();
    int                              cols = src[0].size();
    std::vector<std::vector<double>> dst(rows, std::vector<double>(cols, 0.0));

    for (int i = half_kern; i < rows + half_kern; i++)
    {
        for (int j = half_kern; j < cols + half_kern; j++)
        {
            std::vector<double> tmps;
            for (int m = i - half_kern; m <= i + half_kern; m++)
            {
                for (int n = j - half_kern; n <= j + half_kern; n++)
                {
                    tmps.push_back(image_padded[m][n]);
                }
            }
            std::sort(tmps.begin(), tmps.end());
            // ȥ��ǰ���d/2��Ԫ�أ��������ֵ
            double sum                        = std::accumulate(tmps.begin() + d / 2, tmps.end() - d / 2, 0);
            dst[i - half_kern][j - half_kern] = sum / (kern_size * kern_size - d);
        }
    }
    return dst;
}

std::vector<std::vector<double>>
IPL::NearestNeighborInterpolation(const std::vector<std::vector<double>>& src, int new_rows, int new_cols)
{
    int  rows = src.size();
    int  cols = src[0].size();
    auto res  = IPL::MakeVector2D(new_rows, new_cols);
    for (int i = 0; i < new_rows; i++)
    {
        for (int j = 0; j < new_cols; j++)
        {
            int r = std::round(i / (double)new_rows * rows);
            int c = std::round(j / (double)new_cols * cols);
            if (r >= rows)
                r = rows - 1;
            if (c >= cols)
                c = cols - 1;
            res[i][j] = src[r][c];
        }
    }

    return res;
}

bool IPL::IsOdd(int num) { return (num % 2); }

std::vector<std::vector<double>> IPL::HistogramEqualization(const std::vector<std::vector<double>>& src)
{
    std::vector<std::vector<double>> dst = src;

    int num_pixels = src.size() * src[0].size();

    int CDF[256] = {0};

    for (int i = 0; i < src.size(); i++)
    {
        for (int j = 0; j < src[0].size(); j++)
        {
            CDF[(int)src[i][j]]++;
        }
    }
    for (int i = 1; i < 256; i++)
    {
        CDF[i] += CDF[i - 1];
    }
    for (int i = 0; i < 256; i++)
    {
        double L_1 = 255.0; // L minus 1

        CDF[i] = (int)(CDF[i] * L_1 / num_pixels);
        // CDF[i] = std::min(255, CDF[i]);
        // CDF[i] = std::max(0, CDF[i]);
        assert(CDF[i] >= 0 && CDF[i] <= 255);
    }

    for (int i = 0; i < src.size(); i++)
    {
        for (int j = 0; j < src[0].size(); j++)
        {
            dst[i][j] = CDF[(int)src[i][j]];
        }
    }

    return dst;
}
