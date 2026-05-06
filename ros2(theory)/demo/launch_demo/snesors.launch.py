from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import Node

def generate_launch_description():
    # 声明它需要的参数
    use_sim_time_arg = DeclareLaunchArgument('use_sim_time', default_value='false')
    use_sim_time = LaunchConfiguration('use_sim_time')

    lidar_node = Node(
        package='slam_toolbox',
        executable='sync_slam_toolbox_node',
        parameters=[{'use_sim_time': use_sim_time}]
    )
    camera_node = Node(
        package='usb_cam',
        executable='usb_cam_node',
        parameters=[{'use_sim_time': use_sim_time}]
    )

    return LaunchDescription([
        use_sim_time_arg,
        lidar_node,
        camera_node,
    ])