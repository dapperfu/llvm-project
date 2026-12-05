"""StrictDoc project configuration for the MPC5744P LLVM toolchain requirements.

Run StrictDoc through the Makefile in this directory (make strictdoc-help).
"""

from strictdoc.core.project_config import ProjectConfig


def create_config() -> ProjectConfig:
    return ProjectConfig(
        project_title="MPC5744P LLVM Toolchain Requirements",
        project_features=[
            "TABLE_SCREEN",
            "TRACEABILITY_SCREEN",
            "DEEP_TRACEABILITY_SCREEN",
            "SEARCH",
            "TRACEABILITY_MATRIX_SCREEN",
        ],
    )
