"""This module is intended to utilities for PyQt5 shims"""
import inspect
import warnings

from enum import Enum, EnumType, IntEnum, IntFlag

_BITWISE_WARNING = "This bitwise operation relies on a PyQt5 shim feature. " \
    "If PyQt5 is not imported, it won't work. " \
    "For PySide6, use <EnumOrFlag>.value for bitwise operations instead"


def _patch(obj, level=0):
    if not inspect.isclass(obj):
        return

    if not hasattr(obj, "__dir__"):
        return  # __dict__ doesn't work for PySide6 objects

    if isinstance(obj, EnumType):
        if issubclass(obj, (IntEnum, IntFlag)):  # Already support bitwise ops
            return

        obj.__or__ = patched_or
        return

    if level >= 2:
        return
    for attr in sorted(dir(obj)):  # Ensure order
        if attr.startswith("__"):  # Skip dunder attributes
            continue
        _patch(getattr(obj, attr), level+1)


def _clone_module(globals_dict, original_module):
    """Copy all non-dunder attributes to current module's global scope"""
    for attr in dir(original_module):
        if attr.startswith("__"):
            continue

        obj = getattr(original_module, attr)
        _patch(obj)
        globals_dict[attr] = obj


def patched_or(self, other):
    """Patched __or__ to perform bitwise OR between enum value and int"""
    if isinstance(other, int):
        warn_once_per_module(_BITWISE_WARNING)
        return self.value | other
    if isinstance(other, (Enum, EnumType)):
        if isinstance(other, type(self)):
            warn_once_per_module(_BITWISE_WARNING)
        return type(self)(self.value | other.value)
    return NotImplemented


def warn_once_per_module(message, *,  module_name=None):
    """
    Show a warning once per calling module, from the correct user code location
    """
    if module_name is None:
        module_name = __name__
    stack = inspect.stack()
    user_frame_index = 0

    # Find first frame outside the current module
    for i, frame_info in enumerate(stack):
        frame = frame_info.frame
        mod = inspect.getmodule(frame)
        mod_name = mod.__name__ if mod else ""
        if mod_name != module_name:
            user_frame_index = i
            break

    warnings.warn(message, RuntimeWarning, stacklevel=user_frame_index+1)
