from launch import LaunchDescription
from launch.actions import IncludeLaunchDescription
from launch.substitutions import Command, PathJoinSubstitution
from launch_ros.substitutions import FindPackageShare
from launch_ros.actions import Node
from launch_ros.parameter_descriptions import ParameterValue

def generate_launch_description():
    pkg = FindPackageShare("amr_description")
    xacro_file = PathJoinSubstitution([pkg, "urdf", "amr.urdf.xacro"])

    robot_description = ParameterValue(Command(["xacro ", xacro_file]), value_type=str)

    sim_launch = PathJoinSubstitution(
        [FindPackageShare("ros_gz_sim"), "launch", "gz_sim.launch.py"]
    )

    return LaunchDescription([
        IncludeLaunchDescription(
            sim_launch,
            launch_arguments={"gz_args": "-r empty.sdf"}.items(),
        ),

        Node (
            package="robot_state_publisher",
            executable="robot_state_publisher",
            parameters=[{"robot_description": robot_description, "use_sim_time": True}],
        ),

        Node(
            package="ros_gz_sim", 
            executable="create",
            arguments=["-topic", "robot_description", "-name", "amr", "-x", "0.0", "-y", "0.0", "-z", "0.02"],
        ), 

        Node(
            package="ros_gz_bridge", 
            executable="parameter_bridge",
            arguments=["/clock@rosgraph_msgs/msg/Clock[gz.msgs.Clock"]  
        ), 

        Node(
            package="controller_manager",
            executable="spawner",
            arguments=["joint_state_broadcaster", "diff_drive_base_controller", 
                       "--controller-ros-args", "-r /diff_drive_base_controller/cmd_vel:=/cmd_vel", 
                       "--controller-ros-args", "-r /diff_drive_base_controller/odom:=/odom"],
        )
    ])