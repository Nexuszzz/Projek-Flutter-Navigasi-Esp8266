import 'dart:async';
import 'dart:convert';
import 'package:flutter/material.dart';
import 'package:flutter/services.dart';
import 'package:http/http.dart' as http;
import 'package:shared_preferences/shared_preferences.dart';

// Conditional import for notification listener
import 'notification_service.dart';

void main() {
  WidgetsFlutterBinding.ensureInitialized();
  runApp(const CatDriveApp());
}

class CatDriveApp extends StatelessWidget {
  const CatDriveApp({super.key});

  @override
  Widget build(BuildContext context) {
    return MaterialApp(
      title: 'CatDrive Nav',
      debugShowCheckedModeBanner: false,
      theme: ThemeData.dark().copyWith(
        scaffoldBackgroundColor: const Color(0xFF0D1117),
        primaryColor: const Color(0xFF00D4FF),
        colorScheme: const ColorScheme.dark(
          primary: Color(0xFF00D4FF),
          secondary: Color(0xFF00FF88),
        ),
      ),
      home: const HomePage(),
    );
  }
}

class HomePage extends StatefulWidget {
  const HomePage({super.key});

  @override
  State<HomePage> createState() => _HomePageState();
}

class _HomePageState extends State<HomePage> {
  final TextEditingController _ipController = TextEditingController();
  
  bool _isListening = false;
  bool _hasPermission = false;
  bool _serviceAvailable = false;
  String _lastRoad = '';
  String _lastDistance = '';
  String _lastETA = '';
  String _connectionStatus = 'Ready';
  String _errorMessage = '';
  int _sentCount = 0;
  
  NotificationService? _notificationService;

  @override
  void initState() {
    super.initState();
    _initializeApp();
  }

  Future<void> _initializeApp() async {
    await _loadSettings();
    await _initNotificationService();
  }

  Future<void> _loadSettings() async {
    try {
      final prefs = await SharedPreferences.getInstance();
      if (mounted) {
        setState(() {
          _ipController.text = prefs.getString('esp_ip') ?? '192.168.245.92';
        });
      }
    } catch (e) {
      debugPrint('Error loading settings: $e');
    }
  }

  Future<void> _saveSettings() async {
    try {
      final prefs = await SharedPreferences.getInstance();
      await prefs.setString('esp_ip', _ipController.text);
    } catch (e) {
      debugPrint('Error saving settings: $e');
    }
  }

  Future<void> _initNotificationService() async {
    try {
      _notificationService = NotificationService();
      final available = await _notificationService!.isAvailable();
      
      if (mounted) {
        setState(() {
          _serviceAvailable = available;
        });
      }
      
      if (available) {
        await _checkPermission();
      }
    } catch (e) {
      debugPrint('Notification service not available: $e');
      if (mounted) {
        setState(() {
          _serviceAvailable = false;
          _errorMessage = 'Notification service not available';
        });
      }
    }
  }

  Future<void> _checkPermission() async {
    if (!_serviceAvailable || _notificationService == null) return;
    
    try {
      final hasPermission = await _notificationService!.hasPermission();
      if (mounted) {
        setState(() {
          _hasPermission = hasPermission;
        });
      }
    } catch (e) {
      debugPrint('Error checking permission: $e');
    }
  }

  Future<void> _requestPermission() async {
    if (!_serviceAvailable || _notificationService == null) {
      _showSnackBar('Notification service not available on this device');
      return;
    }
    
    try {
      final granted = await _notificationService!.requestPermission();
      if (mounted) {
        setState(() {
          _hasPermission = granted;
        });
      }
    } catch (e) {
      _showSnackBar('Error requesting permission: $e');
    }
  }

  void _startListening() {
    if (!_serviceAvailable) {
      _showSnackBar('Notification service not available. Use Demo mode.');
      return;
    }
    
    if (!_hasPermission) {
      _requestPermission();
      return;
    }

    try {
      _notificationService?.startListening((title, content) {
        _handleNotification(title, content);
      });
      
      if (mounted) {
        setState(() {
          _isListening = true;
          _connectionStatus = 'Listening for Google Maps...';
        });
      }
    } catch (e) {
      _showSnackBar('Error starting listener: $e');
    }
  }

  void _stopListening() {
    try {
      _notificationService?.stopListening();
    } catch (e) {
      debugPrint('Error stopping listener: $e');
    }
    
    if (mounted) {
      setState(() {
        _isListening = false;
        _connectionStatus = 'Stopped';
      });
    }
  }

  void _handleNotification(String title, String content) {
    if (mounted) {
      setState(() {
        _lastRoad = title;
        _lastDistance = content;
      });
    }
    _sendToESP(title, content);
  }

  Future<void> _sendToESP(String road, String distance) async {
    final ip = _ipController.text.trim();
    if (ip.isEmpty) {
      _showSnackBar('Please enter ESP8266 IP address');
      return;
    }

    try {
      final url = Uri.parse('http://$ip/nav');
      final body = jsonEncode({
        'navigation': {
          'next_road': road,
          'next_road_distance': distance,
        },
        'speed': 0,
      });

      final response = await http.post(
        url,
        headers: {'Content-Type': 'application/json'},
        body: body,
      ).timeout(const Duration(seconds: 5));

      if (mounted) {
        setState(() {
          if (response.statusCode == 200) {
            _connectionStatus = 'Sent ✓';
            _sentCount++;
          } else {
            _connectionStatus = 'Error: ${response.statusCode}';
          }
        });
      }
    } on TimeoutException {
      if (mounted) {
        setState(() {
          _connectionStatus = 'Timeout - check IP';
        });
      }
    } catch (e) {
      if (mounted) {
        setState(() {
          _connectionStatus = 'Error: Connection failed';
        });
      }
      debugPrint('HTTP Error: $e');
    }
  }

  Future<void> _testConnection() async {
    setState(() {
      _connectionStatus = 'Testing...';
      _lastRoad = 'Test Connection';
      _lastDistance = '100m';
    });

    await _sendToESP('Test Connection', '100m');
  }

  Future<void> _runDemo() async {
    final roads = ['Jl. Soekarno Hatta', 'Belok Kanan', 'Jl. Sudirman', 'Belok Kiri', 'Sampai Tujuan'];
    final distances = ['500m', '200m', '1.2km', '100m', 'Tiba'];
    final etas = ['8 min', '6 min', '4 min', '2 min', '0 min'];

    for (int i = 0; i < roads.length; i++) {
      if (mounted) {
        setState(() {
          _lastRoad = roads[i];
          _lastDistance = distances[i];
          _lastETA = etas[i];
          _connectionStatus = 'Demo: ${i + 1}/${roads.length}';
        });
      }
      
      await _sendToESP(roads[i], distances[i]);
      await Future.delayed(const Duration(seconds: 2));
    }
    
    if (mounted) {
      setState(() {
        _connectionStatus = 'Demo completed!';
        _lastETA = '';
      });
    }
  }

  void _showSnackBar(String message) {
    if (mounted) {
      ScaffoldMessenger.of(context).showSnackBar(
        SnackBar(content: Text(message), duration: const Duration(seconds: 2)),
      );
    }
  }

  @override
  void dispose() {
    _notificationService?.stopListening();
    _ipController.dispose();
    super.dispose();
  }

  @override
  Widget build(BuildContext context) {
    return Scaffold(
      appBar: AppBar(
        title: const Row(
          children: [
            Icon(Icons.directions_car, color: Color(0xFF00D4FF)),
            SizedBox(width: 10),
            Text('CatDrive Nav', style: TextStyle(color: Colors.white, fontSize: 20)),
          ],
        ),
        backgroundColor: const Color(0xFF161B22),
        elevation: 0,
      ),
      body: SafeArea(
        child: SingleChildScrollView(
          padding: const EdgeInsets.all(16),
          child: Column(
            crossAxisAlignment: CrossAxisAlignment.stretch,
            children: [
              // Status Card
              _buildCard(
                child: Column(
                  crossAxisAlignment: CrossAxisAlignment.start,
                  children: [
                    Row(
                      mainAxisAlignment: MainAxisAlignment.spaceBetween,
                      children: [
                        const Text('Status', style: TextStyle(fontSize: 18, fontWeight: FontWeight.bold)),
                        _buildStatusBadge(),
                      ],
                    ),
                    const SizedBox(height: 12),
                    _buildInfoRow(
                      icon: _serviceAvailable ? Icons.check_circle : Icons.error,
                      color: _serviceAvailable ? Colors.green : Colors.orange,
                      text: _serviceAvailable ? 'Service: Available' : 'Service: Demo Mode Only',
                    ),
                    const SizedBox(height: 6),
                    _buildInfoRow(
                      icon: _hasPermission ? Icons.notifications_active : Icons.notifications_off,
                      color: _hasPermission ? Colors.green : Colors.grey,
                      text: _hasPermission ? 'Notifications: Enabled' : 'Notifications: Disabled',
                    ),
                    const SizedBox(height: 6),
                    Text('Sent: $_sentCount | $_connectionStatus', 
                      style: const TextStyle(color: Colors.grey, fontSize: 13)),
                  ],
                ),
              ),

              const SizedBox(height: 16),

              // ESP8266 IP Config
              _buildCard(
                child: Column(
                  crossAxisAlignment: CrossAxisAlignment.start,
                  children: [
                    const Text('ESP8266 IP Address', style: TextStyle(fontSize: 16, fontWeight: FontWeight.bold)),
                    const SizedBox(height: 10),
                    TextField(
                      controller: _ipController,
                      onChanged: (_) => _saveSettings(),
                      keyboardType: TextInputType.number,
                      decoration: InputDecoration(
                        hintText: '192.168.x.x',
                        prefixIcon: const Icon(Icons.router, color: Color(0xFF00D4FF)),
                        border: OutlineInputBorder(borderRadius: BorderRadius.circular(10)),
                        filled: true,
                        fillColor: const Color(0xFF21262D),
                        contentPadding: const EdgeInsets.symmetric(horizontal: 16, vertical: 14),
                      ),
                    ),
                  ],
                ),
              ),

              const SizedBox(height: 16),

              // Control Buttons
              Row(
                children: [
                  Expanded(
                    child: ElevatedButton.icon(
                      onPressed: _isListening ? _stopListening : _startListening,
                      icon: Icon(_isListening ? Icons.stop : Icons.play_arrow),
                      label: Text(_isListening ? 'Stop' : 'Start'),
                      style: ElevatedButton.styleFrom(
                        backgroundColor: _isListening ? Colors.red : const Color(0xFF00D4FF),
                        foregroundColor: _isListening ? Colors.white : Colors.black,
                        padding: const EdgeInsets.symmetric(vertical: 16),
                        shape: RoundedRectangleBorder(borderRadius: BorderRadius.circular(10)),
                      ),
                    ),
                  ),
                  const SizedBox(width: 10),
                  Expanded(
                    child: ElevatedButton.icon(
                      onPressed: _testConnection,
                      icon: const Icon(Icons.wifi),
                      label: const Text('Test'),
                      style: ElevatedButton.styleFrom(
                        backgroundColor: const Color(0xFF238636),
                        foregroundColor: Colors.white,
                        padding: const EdgeInsets.symmetric(vertical: 16),
                        shape: RoundedRectangleBorder(borderRadius: BorderRadius.circular(10)),
                      ),
                    ),
                  ),
                ],
              ),

              const SizedBox(height: 10),

              ElevatedButton.icon(
                onPressed: _runDemo,
                icon: const Icon(Icons.movie),
                label: const Text('Run Demo Navigation'),
                style: ElevatedButton.styleFrom(
                  backgroundColor: const Color(0xFFE94560),
                  foregroundColor: Colors.white,
                  padding: const EdgeInsets.symmetric(vertical: 16),
                  shape: RoundedRectangleBorder(borderRadius: BorderRadius.circular(10)),
                ),
              ),

              const SizedBox(height: 16),

              // Navigation Preview
              _buildCard(
                child: Column(
                  crossAxisAlignment: CrossAxisAlignment.start,
                  children: [
                    Row(
                      mainAxisAlignment: MainAxisAlignment.spaceBetween,
                      children: [
                        const Text('Navigation Preview', style: TextStyle(fontSize: 16, fontWeight: FontWeight.bold)),
                        if (_lastETA.isNotEmpty)
                          Container(
                            padding: const EdgeInsets.symmetric(horizontal: 10, vertical: 4),
                            decoration: BoxDecoration(
                              color: const Color(0xFF00D4FF).withOpacity(0.2),
                              borderRadius: BorderRadius.circular(8),
                            ),
                            child: Row(
                              mainAxisSize: MainAxisSize.min,
                              children: [
                                const Icon(Icons.access_time, size: 14, color: Color(0xFF00D4FF)),
                                const SizedBox(width: 4),
                                Text(_lastETA, style: const TextStyle(color: Color(0xFF00D4FF), fontSize: 12)),
                              ],
                            ),
                          ),
                      ],
                    ),
                    const SizedBox(height: 12),
                    Container(
                      padding: const EdgeInsets.all(16),
                      decoration: BoxDecoration(
                        gradient: const LinearGradient(
                          colors: [Color(0xFF1E3A5F), Color(0xFF0D1117)],
                          begin: Alignment.topLeft,
                          end: Alignment.bottomRight,
                        ),
                        borderRadius: BorderRadius.circular(12),
                        border: Border.all(color: const Color(0xFF00D4FF).withOpacity(0.3)),
                      ),
                      child: Column(
                        children: [
                          // Direction Arrow
                          _buildDirectionArrow(_lastRoad),
                          const SizedBox(height: 8),
                          // Road/Instruction
                          Text(
                            _lastRoad.isEmpty ? 'Waiting for data...' : _lastRoad,
                            style: const TextStyle(fontSize: 18, fontWeight: FontWeight.bold),
                            textAlign: TextAlign.center,
                          ),
                          const SizedBox(height: 4),
                          // Distance
                          Text(
                            _lastDistance.isEmpty ? '---' : _lastDistance,
                            style: const TextStyle(fontSize: 28, color: Color(0xFF00FF88), fontWeight: FontWeight.bold),
                          ),
                        ],
                      ),
                    ),
                  ],
                ),
              ),

              if (!_hasPermission && _serviceAvailable) ...[
                const SizedBox(height: 16),
                ElevatedButton.icon(
                  onPressed: _requestPermission,
                  icon: const Icon(Icons.security),
                  label: const Text('Grant Notification Access'),
                  style: ElevatedButton.styleFrom(
                    backgroundColor: Colors.orange,
                    foregroundColor: Colors.white,
                    padding: const EdgeInsets.symmetric(vertical: 16),
                    shape: RoundedRectangleBorder(borderRadius: BorderRadius.circular(10)),
                  ),
                ),
              ],
            ],
          ),
        ),
      ),
    );
  }

  Widget _buildStatusBadge() {
    return Container(
      padding: const EdgeInsets.symmetric(horizontal: 12, vertical: 6),
      decoration: BoxDecoration(
        color: _isListening ? Colors.green.withOpacity(0.2) : Colors.red.withOpacity(0.2),
        borderRadius: BorderRadius.circular(20),
        border: Border.all(color: _isListening ? Colors.green : Colors.red, width: 1),
      ),
      child: Text(
        _isListening ? 'ACTIVE' : 'INACTIVE',
        style: TextStyle(
          color: _isListening ? Colors.green : Colors.red,
          fontWeight: FontWeight.bold,
          fontSize: 12,
        ),
      ),
    );
  }

  Widget _buildInfoRow({required IconData icon, required Color color, required String text}) {
    return Row(
      children: [
        Icon(icon, color: color, size: 16),
        const SizedBox(width: 8),
        Expanded(child: Text(text, style: TextStyle(color: color, fontSize: 13))),
      ],
    );
  }

  Widget _buildCard({required Widget child}) {
    return Container(
      padding: const EdgeInsets.all(16),
      decoration: BoxDecoration(
        color: const Color(0xFF161B22),
        borderRadius: BorderRadius.circular(12),
        border: Border.all(color: const Color(0xFF30363D)),
      ),
      child: child,
    );
  }

  // Detect direction from text and return appropriate arrow
  Widget _buildDirectionArrow(String text) {
    final lowerText = text.toLowerCase();
    IconData icon;
    double rotation = 0;
    Color color = Colors.white;
    
    if (lowerText.contains('kiri') || lowerText.contains('left')) {
      icon = Icons.turn_left;
      color = const Color(0xFF00D4FF);
    } else if (lowerText.contains('kanan') || lowerText.contains('right')) {
      icon = Icons.turn_right;
      color = const Color(0xFF00D4FF);
    } else if (lowerText.contains('putar') || lowerText.contains('u-turn') || lowerText.contains('balik')) {
      icon = Icons.u_turn_left;
      color = const Color(0xFFFFD700);
    } else if (lowerText.contains('tiba') || lowerText.contains('sampai') || lowerText.contains('tujuan') || lowerText.contains('arrive') || lowerText.contains('destination')) {
      icon = Icons.flag;
      color = const Color(0xFF00FF88);
    } else if (lowerText.contains('bundaran') || lowerText.contains('roundabout')) {
      icon = Icons.rotate_right;
      color = const Color(0xFF00D4FF);
    } else {
      // Default: straight arrow
      icon = Icons.arrow_upward;
      color = Colors.white;
    }
    
    return Container(
      width: 70,
      height: 70,
      decoration: BoxDecoration(
        color: color.withOpacity(0.15),
        shape: BoxShape.circle,
        border: Border.all(color: color.withOpacity(0.5), width: 2),
      ),
      child: Icon(icon, size: 40, color: color),
    );
  }
}

