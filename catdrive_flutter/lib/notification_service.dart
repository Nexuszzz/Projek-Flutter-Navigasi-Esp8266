import 'dart:async';
import 'package:flutter/foundation.dart';
import 'package:notification_listener_service/notification_event.dart';
import 'package:notification_listener_service/notification_listener_service.dart';

/// Service wrapper for notification listener
/// Handles all interaction with the native notification service
class NotificationService {
  StreamSubscription<ServiceNotificationEvent>? _subscription;
  Function(String title, String content)? _callback;
  bool _isListening = false;
  
  /// Check if notification listener service is available
  Future<bool> isAvailable() async {
    try {
      // Just try to check permission - if it works, service is available
      await NotificationListenerService.isPermissionGranted();
      return true;
    } catch (e) {
      debugPrint('NotificationService.isAvailable error: $e');
      return false;
    }
  }
  
  /// Check if app has notification access permission
  Future<bool> hasPermission() async {
    try {
      final result = await NotificationListenerService.isPermissionGranted();
      return result;
    } catch (e) {
      debugPrint('NotificationService.hasPermission error: $e');
      return false;
    }
  }
  
  /// Request notification access permission
  Future<bool> requestPermission() async {
    try {
      final result = await NotificationListenerService.requestPermission();
      return result;
    } catch (e) {
      debugPrint('NotificationService.requestPermission error: $e');
      return false;
    }
  }
  
  /// Start listening to notifications
  void startListening(Function(String title, String content) callback) {
    if (_isListening) return;
    
    _callback = callback;
    _isListening = true;
    
    try {
      _subscription = NotificationListenerService.notificationsStream.listen(
        (ServiceNotificationEvent event) {
          _handleNotification(event);
        },
        onError: (error) {
          debugPrint('Notification stream error: $error');
        },
      );
    } catch (e) {
      debugPrint('NotificationService.startListening error: $e');
      _isListening = false;
    }
  }
  
  void _handleNotification(ServiceNotificationEvent event) {
    // Only process Google Maps notifications
    if (event.packageName == 'com.google.android.apps.maps') {
      final title = event.title ?? '';
      final content = event.content ?? '';
      
      debugPrint('Google Maps notification: $title | $content');
      
      _callback?.call(title, content);
    }
  }
  
  /// Stop listening to notifications
  void stopListening() {
    _subscription?.cancel();
    _subscription = null;
    _callback = null;
    _isListening = false;
  }
  
  /// Check if currently listening
  bool get isListening => _isListening;
}
