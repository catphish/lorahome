require 'socket'
require 'securerandom'
require 'digest'
require 'thread'
require 'irb'
require 'openssl'

PACKET_TYPES = { 1 => 'Greeting', 2 => 'Switch' }

Thread.abort_on_exception = true

$socket = UDPSocket.new
$socket.bind('10.210.1.110', 42424)

$psk = [127, 96, 69, 7, 254, 254, 216, 148, 191, 158, 1, 127, 10, 39, 30, 35, 180, 128, 12, 20, 63, 148, 101, 34, 35, 151, 228, 172, 225, 185, 235, 167].pack('C*')
$remote_ip        = nil
$remote_port      = nil
$remote_device_id = nil
$remote_counter   = nil
$remote_rng       = nil
$local_rng        = SecureRandom.random_bytes(32)
$local_counter    = 0

def send_greeting
  packet = [$remote_device_id, 1, $local_rng, $local_counter].pack('Q>' 'C' 'a32' 'N')
  $socket.send(packet, 0, $remote_ip, $remote_port)
end

def send_switch(value)
  $remote_counter += 1
  packet = [$remote_device_id, 2, $remote_rng, $remote_counter].pack('Q>' 'C' 'a32' 'N')
  packet << [value].pack('C')
  packet << "\0" * 255
  packet << Digest::SHA256.digest($psk + Digest::SHA256.digest($psk+packet))
  $socket.send(packet, 0, $remote_ip, $remote_port)
end

Thread.new do
  loop do
    data, addr = $socket.recvfrom(1500)
                  device_id, packet_type, rng,  counter, data,   data_hash =
      data.unpack('Q>'      'C'           'a32' 'N'      'a256' 'a32')

    puts "Received packet"
    puts "  Device ID:   #{device_id}"
    puts "  Packet Type: #{PACKET_TYPES[packet_type]}"
    puts "  RNG:         #{rng.bytes.map { |b| b.to_s(16).rjust(2, '0') }.join}"
    puts "  Counter:     #{counter}"
    puts "  Data:        #{data.bytes.map { |b| b.to_s(16).rjust(2, '0') }.join}"
    puts "  Data Hash:   #{data_hash.bytes.map { |b| b.to_s(16).rjust(2, '0') }.join}"
    
    case packet_type
    when 1
      # Received greeting, send one back
      $remote_ip = addr[3]
      $remote_port = addr[1]
      $remote_device_id = device_id
      $remote_counter = counter
      $remote_rng = rng
      send_greeting
    end

  end
end

IRB.start
