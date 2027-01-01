from setuptools import find_packages, setup
import os
from glob import glob

package_name = 'python_pkg'

setup(
    name=package_name,
    version='0.0.0',
    packages=find_packages(exclude=['test']),
    data_files=[
        ('share/ament_index/resource_index/packages', ['resource/' + package_name]),
        ('share/' + package_name, ['package.xml']),
        # 1. 打包模型文件
        (os.path.join('lib', 'python3.10', 'site-packages', package_name, 'models'),
         glob(os.path.join(package_name, 'models', '*.pt'))),
        # 2. 打包图片文件
        (os.path.join('lib', 'python3.10', 'site-packages', package_name, 'data'),
         glob(os.path.join(package_name, 'data', '*.jpg')) +
         glob(os.path.join(package_name, 'data', '*.png')) +
         glob(os.path.join(package_name, 'data', '*.JPG')) +
         glob(os.path.join(package_name, 'data', '*.PNG'))),
    ],
    install_requires=['setuptools', 'ament_index_python'],
    zip_safe=True,
    maintainer='zros',
    maintainer_email='zros@todo.todo',
    description='YOLOv26 猫狗识别 ROS 2 包',
    license='Apache-2.0',
    extras_require={'test': ['pytest']},
    entry_points={
        'console_scripts': [
            'dog_cat_detect = python_pkg.dog_cat_detect:main',
        ],
    },
)
