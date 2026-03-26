// Copyright (c) FIRST and other WPILib contributors.
// Open Source Software; you can modify and/or share it under the terms of
// the WPILib BSD license file in the root directory of this project.

package frc.robot.commands;

import edu.wpi.first.wpilibj2.command.Command;
import frc.robot.subsystems.Camera;

/** Default command that guarantees the Pixy2 stream is running for drivers. */
public class Vision extends Command {
  private final Camera m_camera;

  public Vision(Camera camera) {
    m_camera = camera;
    addRequirements(camera);
  }

  @Override
  public void initialize() {
    m_camera.startDriverStream();
  }

  @Override
  public void execute() {
    m_camera.startDriverStream();
  }

  @Override
  public void end(boolean interrupted) {}

  @Override
  public boolean isFinished() {
    return false;
  }

  @Override
  public boolean runsWhenDisabled() {
    return true;
  }
}
