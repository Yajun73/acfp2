<?php
	require_once("../php_python.php"); 
	$opt = $_GET['opt'];

	switch ($opt)
	{
		case "get_abc_service":
			$ret = ppython("abc1::get_abc_service");
			echo $ret;
			break;
		case "set_abc_service":
			$abc_service_val = $_GET['abc_service_val'];
			$ret = ppython("abc1::set_abc_service",  $abc_service_val);
			echo $ret;
			break;
		case "get_abc_setting":
			$ret = ppython("abc1::get_abc_setting");
			echo json_encode($ret);
			break;
		case "set_abc_setting":
			$abc_freq_idx_val = $_GET['abc_freq_idx_val'];
			$abc_ampl_val = $_GET['abc_ampl_val'];
			$abc_theta_val = $_GET['abc_theta_val'];
			$abc_iter_val = $_GET['abc_iter_val'];
			$ret = ppython("abc1::set_abc_setting", $abc_freq_idx_val, $abc_ampl_val, $abc_theta_val, $abc_iter_val);
			echo $ret;
			break;
		case "get_abc_algo":
			$ret = ppython("abc1::get_abc_algo");
			echo $ret;
			break;
		case "set_abc_algo":
			$abc_algo_val = $_GET['abc_algo_val'];
			$ret = ppython("abc1::set_abc_algo",  $abc_algo_val);
			echo $ret;
			break;
		case "get_abc_pid":
			$idx = $_GET['idx'];
			$ret = ppython("abc1::get_abc_pid", $idx);
			echo json_encode($ret);
			break;
		case "set_abc_pid":
			$idx = $_GET['idx'];
			$abc_p_val = $_GET['abc_p_val'];
			$abc_i_val = $_GET['abc_i_val'];
			$abc_d_val = $_GET['abc_d_val'];
			$abc_i_min_val = $_GET['abc_i_min_val'];
			$abc_i_max_val = $_GET['abc_i_max_val'];
			$abc_polarity_val = $_GET['abc_polarity_val'];
			$abc_step_val = $_GET['abc_step_val'];
			$abc_method_val = $_GET['abc_method_val'];
			$abc_target_val = $_GET['abc_target_val'];
			$abc_theta_val = $_GET['abc_theta_val'];

			$ret = ppython("abc1::set_abc_pid", $idx, $abc_p_val, $abc_i_val, $abc_d_val, $abc_i_min_val, $abc_i_max_val, $abc_polarity_val, $abc_step_val, $abc_method_val, $abc_target_val, $abc_theta_val);
			echo $ret;
			break;
		case "set_abc_dither_set":
			$abc_dither_ch = $_GET['abc_dither_ch'];
			$abc_dither_ph = $_GET['abc_dither_ph'];
			$ret = ppython("abc1::set_abc_dither_set", $abc_dither_ch, $abc_dither_ph);
			echo $ret;
			break;
		case "get_abc_dither_set":
			$ret = ppython("abc1::get_abc_dither_set");
			echo $ret;
			break;
		case "get_abc_dither":
			$ret = ppython("abc1::get_abc_dither");
			echo $ret;
			break;
		case "set_abc_dither":
			$abc_dither_val = $_GET['abc_dither_val'];
			$ret = ppython("abc1::set_abc_dither",  $abc_dither_val);
			echo $ret;
			break;
		case "get_abc_demod":
			$ret = ppython("abc1::get_abc_demod");
			echo $ret;
			break;
		case "get_abc_chart_data":
			$ret = ppython("abc1::get_abc_chart_data");
			echo $ret;
			break;
		default:
			echo "null";
	}
?>