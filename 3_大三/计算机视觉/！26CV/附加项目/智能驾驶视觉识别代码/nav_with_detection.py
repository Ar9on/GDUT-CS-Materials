#!/usr/bin/env python3
import csv
import multiprocessing

import rclpy
from rclpy.action import ActionClient
from rclpy.node import Node
from geometry_msgs.msg import PoseStamped, Twist
from nav2_msgs.action import NavigateThroughPoses
from std_msgs.msg import String

from vision_detection import capture_frames, run_red_light_detection, run_zebra_detection


class NavThroughPosesClient(Node):
    def __init__(self):
        super().__init__('nav_through_poses_client')
        self._action_client = ActionClient(self, NavigateThroughPoses, 'navigate_through_poses')
        self.cmd_vel_sub = self.create_subscription(Twist, '/cmd_vel', self.cmd_vel_callback, 10)
        self.car_cmd_vel_pub = self.create_publisher(Twist, '/car_cmd_vel', 10)
        self.detect_sub = self.create_subscription(String, '/detect', self.detect_callback, 10)
        self.distance_remaining = None
        self.is_paused = False
        self.pause_until = None

    def send_goal(self, poses):
        goal_msg = NavigateThroughPoses.Goal()
        goal_msg.poses = poses
        self._action_client.wait_for_server(timeout_sec=10.0)
        future = self._action_client.send_goal_async(goal_msg, feedback_callback=self.feedback_callback)
        future.add_done_callback(self.goal_response_callback)

    def goal_response_callback(self, future):
        goal_handle = future.result()
        if not goal_handle.accepted:
            self.get_logger().info('Goal rejected')
            return
        self.get_logger().info('Goal accepted')
        result_future = goal_handle.get_result_async()
        result_future.add_done_callback(self.get_result_callback)

    def get_result_callback(self, future):
        result = future.result().result
        self.get_logger().info(f'Navigation result: {result}')

    def feedback_callback(self, feedback_msg):
        feedback = feedback_msg.feedback
        self.distance_remaining = feedback.distance_remaining
        self.get_logger().info(f'Distance to target: {feedback.distance_remaining:.2f} meters')

    def detect_callback(self, msg):
        if msg.data in ['red', 'white'] and not self.is_paused:
            self.get_logger().info(f'Detected {msg.data}, stopping for 3 seconds...')
            self.pause_until = self.get_clock().now().seconds_nanoseconds()[0] + 3
            self.is_paused = True
            self.car_cmd_vel_pub.publish(Twist())

    def cmd_vel_callback(self, msg):
        now = self.get_clock().now().seconds_nanoseconds()[0]
        if self.is_paused:
            if now >= self.pause_until:
                self.get_logger().info("Resuming movement")
                self.is_paused = False
            else:
                return
        if self.distance_remaining is not None and self.distance_remaining > 0.5:
            self.car_cmd_vel_pub.publish(msg)


def read_waypoints_from_csv(filename):
    waypoints = []
    with open(filename, 'r', encoding='utf-8') as f:
        reader = csv.reader(f)
        for row in reader:
            if len(row) == 4:
                waypoints.append({
                    "x": float(row[0]),
                    "y": float(row[1]),
                    "z": float(row[2]),
                    "w": float(row[3]),
                })
    return waypoints


def main(args=None):
    frame_queue = multiprocessing.Queue(maxsize=10)
    processes = [
        multiprocessing.Process(target=capture_frames, args=(frame_queue,)),
        multiprocessing.Process(target=run_red_light_detection, args=(frame_queue,)),
        multiprocessing.Process(target=run_zebra_detection, args=(frame_queue,)),
    ]
    for process in processes:
        process.start()

    rclpy.init(args=args)
    client = NavThroughPosesClient()
    waypoints = read_waypoints_from_csv('/home/davinci-mini/racecar/src/racecar/scripts/out_test.csv')
    poses = []
    for point in waypoints:
        pose = PoseStamped()
        pose.header.frame_id = 'map'
        pose.pose.position.x = point["x"]
        pose.pose.position.y = point["y"]
        pose.pose.position.z = point["z"]
        pose.pose.orientation.w = point["w"]
        poses.append(pose)

    client.send_goal(poses)
    rclpy.spin(client)

    for process in processes:
        process.terminate()
    rclpy.shutdown()


if __name__ == '__main__':
    main()
