# 将 list 转为频率直方图
import matplotlib.pyplot as plt


def list_to_histogram(data, bins=10):
    plt.hist(data, bins=bins, edgecolor='black')

    # 风格设置
    plt.style.use('Solarize_Light2')

    plt.rcParams['font.sans-serif'] = ['Songti SC']

    plt.xlabel('回调执行延迟/毫秒')
    plt.ylabel('频率/次')
    plt.grid(axis='y', alpha=0.25)
    plt.show()


# 示例用法
if __name__ == "__main__":
    data = [1.2,1.2,2.4,1.6,1.8,3,3.2,3.4,3.6,1.8,3,4.2,3.4,2.6,1.8,2,3.2,1.4,2.6,3.8,3,4.2,1.4,2.6,3.8,2,3.2,3.4,4.6,1.8,2,2.2,3.4,3.6,1.8,2,2.2,2.4,2.6,2.8,4,2.2,2.4,2.6,3.8,2,1.2,2.4,3.6,1.8,2,2.2,3.4,4.6,1.8,2,2.2,3.4,2.6,2.8,3,3.2,3.4,2.6,3.8,4,4.2,3.4,4.6,3.8,4,4.2,3.4,2.6,3.8,4,2.2,2.4,2.6,3.8,2,1.2,2.4,1.6,2.8,2,3.2,3.4,3.6,2.8,3,1.2,2.4,1.6,1.8,2,2.2,3.4,2.6,3.8,4,2.2,1.4,2.6,1.8,3,3.2,1.4,2.6,2.8,4,2.2,1.4,1.6,1.2,2.4,2.6,2.8,4,2.2,2.4,3.6,3.8,4,3.2,3.4,3.6,3.8,4,3.2,4.4,2.6,3.8,4,4.2,3.4,3.6,2.8,3,2.2]
    sum = 0
    mn = 2147483647
    mx = 0
    for i in range(len(data)):
        sum += data[i]
        mn = min(mn, data[i])
        mx = max(mx, data[i])
    print(f"avg: {sum / len(data)} ms")
    print(f"min: {mn} ms")
    print(f"max: {mx} ms")

    list_to_histogram(data, bins=10)
